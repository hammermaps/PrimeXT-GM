/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/
//=========================================================
// Monster Maker - this is an entity that creates monsters
// in the game.
//=========================================================

#include "monstermaker.h"
#include "client.h"
#include "env_warpball.h"
#include "key_reader.h"
#include "locus.h"
#include "warpball.h"
#include "entity_templates.h"

LINK_ENTITY_TO_CLASS( monstermaker, CMonsterMaker );
LINK_ENTITY_TO_CLASS( squadmaker, CMonsterMaker );

// keys that only have another name at the monstermaker
static const char *const RENAMED_KEYS[][2] =
{
	{ "trigger_target", "TriggerTarget" },
	{ "trigger_condition", "TriggerCondition" },
	{ "trigger_alt_condition", "TriggerAltCondition" },
	{ "respawn_as_playerally", "is_player_ally" },
	{ "new_model", "model" },
};

static const char *const FORWARDED_KEYS[] =
{
	"TriggerTarget", "TriggerCondition", "TriggerAltCondition", "trigger_on_death", "is_player_ally", "weapons", "pose", "head", "bodystate",
	"UseSentence", "UnUseSentence", "RefusalSentence", "SpeakAs", "classify", "bloodcolor", "field_of_view", "gibmodel", "minhullsize", "maxhullsize",
	"soundmask", "prisonerto", "ignoredby", "gib_policy", "followage_policy", "energy", "displayname", "freeroam",
};

// Monsters get their size when they spawn. All others need the place of a human.
struct monster_hull_t
{
	const char	*classname;
	float		side, bottom, top;
};

static const monster_hull_t MONSTER_HULLS[] =
{
	{ "monster_alien_controller", 32, 0, 64 },
	{ "monster_alien_grunt", 32, 0, 64 },
	{ "monster_apache", 32, -64, 0 },
	{ "monster_babycrab", 12, 0, 24 },
	{ "monster_barnacle", 16, -32, 0 },
	{ "monster_bigmomma", 95, 0, 190 },
	{ "monster_babygarg", 32, 0, 64 },
	{ "monster_stukabat", 12, 0, 24 },
	{ "monster_flybee", 24, 0, 24 },
	{ "monster_alien_tor", 24, 0, 72 },
	{ "monster_kingpin", 16, 0, 72 },
	{ "monster_robocop", 40, 0, 200 },
	{ "monster_archer", 12, 0, 12 },
	{ "monster_archerfish", 12, 0, 12 },
	{ "monster_floater", 16, 0, 36 },
	{ "monster_bullchicken", 32, 0, 64 },
	{ "monster_bullsquid", 32, 0, 64 },
	{ "monster_cockroach", 1, 0, 2 },
	{ "monster_flyer", 5, 0, 2 },
	{ "monster_gargantua", 80, 0, 214 },
	{ "monster_headcrab", 12, 0, 24 },
	{ "monster_houndeye", 16, 0, 36 },
	{ "monster_panthereye", 24, 0, 64 },
	{ "monster_panther", 24, 0, 64 },
	{ "monster_ichthyosaur", 32, -32, 32 },
	{ "monster_leech", 1, 0, 2 },
	{ "monster_miniturret", 16, -16, 16 },
	{ "monster_nihilanth", 32, 0, 64 },
	{ "monster_osprey", 400, -100, 32 },
	{ "monster_pitdrone", 16, 0, 48 },
	{ "monster_rat", 1, 0, 2 },
	{ "monster_sentry", 16, 0, 64 },
	{ "monster_shockroach", 12, 0, 4 },
	{ "monster_shocktrooper", 24, 0, 72 },
	{ "monster_alien_voltigore", 80, 0, 90 },
	{ "monster_alien_babyvoltigore", 16, 0, 32 },
	{ "monster_penguin", 4, 0, 8 },
	{ "monster_snark", 4, 0, 8 },
	{ "monster_tentacle", 32, 0, 64 },
	{ "monster_turret", 32, -16, 16 },
};

static void MonsterHull( const char *classname, Vector &mins, Vector &maxs )
{
	for( const monster_hull_t &hull : MONSTER_HULLS )
	{
		if( !FStrEq( classname, hull.classname ))
			continue;
		mins = Vector( -hull.side, -hull.side, hull.bottom );
		maxs = Vector( hull.side, hull.side, hull.top );
		return;
	}
	mins = VEC_HUMAN_HULL_MIN;
	maxs = VEC_HUMAN_HULL_MAX;
}

// Keeps the place free until the monster appears.
class CMonsterMakerHull : public CBaseEntity
{
	DECLARE_CLASS( CMonsterMakerHull, CBaseEntity );
public:
	void Think( void ) override
	{
		CMonsterMaker *pMaker = NULL;
		if( !FNullEnt( pev->owner ) && ( FClassnameIs( pev->owner, "monstermaker" ) || FClassnameIs( pev->owner, "squadmaker" )))
			pMaker = static_cast<CMonsterMaker *>( CBaseEntity::Instance( pev->owner ));

		pev->solid = SOLID_NOT;
		UTIL_SetOrigin( this, GetAbsOrigin( ));
		if( pMaker )
			pMaker->SpawnDelayed( GetAbsOrigin(), GetAbsAngles( ));
		UTIL_Remove( this );
	}
};

LINK_ENTITY_TO_CLASS( monstermaker_hull, CMonsterMakerHull );

BEGIN_DATADESC( CMonsterMaker )
	DEFINE_KEYFIELD( m_iszMonsterClassname, FIELD_STRING, "monstertype" ),
	DEFINE_KEYFIELD( m_cNumMonsters, FIELD_INTEGER, "monstercount" ),
	DEFINE_FIELD( m_cLiveChildren, FIELD_INTEGER ),
	DEFINE_FIELD( m_flGround, FIELD_FLOAT ),
	DEFINE_KEYFIELD( m_iMaxLiveChildren, FIELD_INTEGER, "m_imaxlivechildren" ),
	DEFINE_FIELD( m_fActive, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fFadeChildren, FIELD_BOOLEAN ),
	DEFINE_AUTO_ARRAY( m_iszChildKeys, FIELD_STRING ),
	DEFINE_AUTO_ARRAY( m_iszChildValues, FIELD_STRING ),
	DEFINE_FIELD( m_cChildKeys, FIELD_INTEGER ),
	DEFINE_FIELD( m_vecChildMins, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecChildMaxs, FIELD_VECTOR ),
	DEFINE_KEYFIELD( m_iszPlace, FIELD_STRING, "spawnorigin" ),
	DEFINE_KEYFIELD( m_iszFacePosition, FIELD_STRING, "face_position" ),
	DEFINE_KEYFIELD( m_iszWarpball, FIELD_STRING, "warpball" ),
	DEFINE_KEYFIELD( m_iszFireOnDeathNotice, FIELD_STRING, "trigger_on_death_notice" ),
	DEFINE_KEYFIELD( m_iTargetActivator, FIELD_INTEGER, "target_activator" ),
	DEFINE_KEYFIELD( m_iYawDeviation, FIELD_INTEGER, "yawdeviation" ),
	DEFINE_KEYFIELD( m_iBlockerMovesAway, FIELD_INTEGER, "make_blocker_move_away" ),
	DEFINE_FIELD( m_iBacklog, FIELD_INTEGER ),
	DEFINE_FIELD( m_iDelayed, FIELD_INTEGER ),
	DEFINE_KEYFIELD( m_flSpawnDelay, FIELD_FLOAT, "spawndelay" ),
	DEFINE_KEYFIELD( m_flDelayAfterBlocked, FIELD_FLOAT, "delay_after_blocked" ),
	DEFINE_KEYFIELD( m_fGag, FIELD_BOOLEAN, "gag" ),
	DEFINE_KEYFIELD( m_fChangeRenderMode, FIELD_BOOLEAN, "change_rendermode" ),
	DEFINE_FUNCTION( BacklogThink ),
	DEFINE_FUNCTION( ToggleUse ),
	DEFINE_FUNCTION( CyclicUse ),
	DEFINE_FUNCTION( MakerThink ),
END_DATADESC()

void CMonsterMaker :: KeyValue( KeyValueData *pkvd )
{
	
	if ( FStrEq(pkvd->szKeyName, "monstercount") )
	{
		m_cNumMonsters = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq(pkvd->szKeyName, "m_imaxlivechildren") )
	{
		m_iMaxLiveChildren = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq(pkvd->szKeyName, "monstertype") )
	{
		m_iszMonsterClassname = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if ( ReadStringKey( pkvd, "spawnorigin", m_iszPlace ) || ReadStringKey( pkvd, "face_position", m_iszFacePosition )
		|| ReadStringKey( pkvd, "warpball", m_iszWarpball ) || ReadStringKey( pkvd, "xenmaker", m_iszWarpball )
		|| ReadStringKey( pkvd, "trigger_on_death_notice", m_iszFireOnDeathNotice ) || ReadKey( pkvd, "target_activator", m_iTargetActivator )
		|| ReadKey( pkvd, "yawdeviation", m_iYawDeviation ) || ReadKey( pkvd, "make_blocker_move_away", m_iBlockerMovesAway )
		|| ReadKey( pkvd, "spawndelay", m_flSpawnDelay ) || ReadKey( pkvd, "delay_after_blocked", m_flDelayAfterBlocked )
		|| ReadKey( pkvd, "gag", m_fGag ) || ReadKey( pkvd, "change_rendermode", m_fChangeRenderMode ))
	{
		return;
	}
	else if ( pkvd->szKeyName[0] == '#' && pkvd->szKeyName[1] )
	{
		AddChildKey( pkvd->szKeyName + 1, pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
	{
		for ( const auto &names : RENAMED_KEYS )
		{
			if ( !FStrEq( pkvd->szKeyName, names[0] ))
				continue;
			AddChildKey( names[1], pkvd->szValue );
			pkvd->fHandled = TRUE;
			return;
		}
		for ( const char *name : FORWARDED_KEYS )
		{
			if ( !FStrEq( pkvd->szKeyName, name ))
				continue;
			AddChildKey( name, pkvd->szValue );
			pkvd->fHandled = TRUE;
			return;
		}
		BaseClass::KeyValue( pkvd );
	}
}


void CMonsterMaker :: Spawn( )
{
	pev->solid = SOLID_NOT;

	m_cLiveChildren = 0;
	Precache();
	if ( !FStringNull ( pev->targetname ) )
	{
		if ( pev->spawnflags & SF_MONSTERMAKER_CYCLIC )
		{
			SetUse( &CMonsterMaker::CyclicUse );// drop one monster each time we fire
		}
		else
		{
			SetUse( &CMonsterMaker::ToggleUse );// so can be turned on/off
		}

		if ( FBitSet ( pev->spawnflags, SF_MONSTERMAKER_START_ON ) )
		{// start making monsters as soon as monstermaker spawns
			pev->nextthink = gpGlobals->time + m_flDelay;
			m_fActive = TRUE;
			SetThink( &CMonsterMaker::MakerThink );
		}
		else if ( FBitSet( pev->spawnflags, SF_MONSTERMAKER_CYCLIC ) && FBitSet( pev->spawnflags, SF_MONSTERMAKER_BACKLOG ))
		{
			SetThink( &CMonsterMaker::BacklogThink );
		}
		else
		{// wait to be activated.
			m_fActive = FALSE;
			SetThink( &CBaseEntity::SUB_DoNothing );
		}
	}
	else
	{// no targetname, just start.
			pev->nextthink = gpGlobals->time + m_flDelay;
			m_fActive = TRUE;
			SetThink( &CMonsterMaker::MakerThink );
	}

	if ( m_cNumMonsters == 1 )
	{
		m_fFadeChildren = FALSE;
	}
	else
	{
		m_fFadeChildren = TRUE;
	}

	m_flGround = 0;
}

void CMonsterMaker :: Precache( void )
{
	CBaseMonster::Precache();

	PrecacheChild();
	if ( const warpball_t *pWarpball = Warpballs_Find( m_iszWarpball, STRING( m_iszMonsterClassname )))
		Warpballs_Precache( *pWarpball );
}

void CMonsterMaker::AddChildKey( const char *key, const char *value )
{
	if ( m_cChildKeys >= MAX_CHILD_KEYS )
	{
		ALERT( at_error, "%s \"%s\": more than %d keys for the monster, \"%s\" is ignored\n", GetClassname(), GetTargetname(), MAX_CHILD_KEYS, key );
		return;
	}
	m_iszChildKeys[m_cChildKeys] = ALLOC_STRING( key );
	m_iszChildValues[m_cChildKeys] = ALLOC_STRING( value );
	m_cChildKeys++;
}

void CMonsterMaker::ApplyChildKeys( CBaseEntity *pChild, bool report )
{
	for ( int i = 0; i < m_cChildKeys; i++ )
	{
		// the readers take pointers that are not const
		char key[256], value[2048];
		Q_strncpy( key, STRING( m_iszChildKeys[i] ), sizeof( key ));
		Q_strncpy( value, STRING( m_iszChildValues[i] ), sizeof( value ));

		KeyValueData data;
		data.szClassName = const_cast<char *>( STRING( m_iszMonsterClassname ));
		data.szKeyName = key;
		data.szValue = value;
		data.fHandled = FALSE;
		DispatchKeyValue( pChild->edict(), &data );
		if ( report && !data.fHandled )
			ALERT( at_aiconsole, "%s \"%s\": %s has no key \"%s\"\n", GetClassname(), GetTargetname(), STRING( m_iszMonsterClassname ), key );
	}
}

void CMonsterMaker::PrecacheChild( void )
{
	const char *classname = STRING( m_iszMonsterClassname );
	CBaseEntity *pChild = FStringNull( m_iszMonsterClassname ) ? NULL : CreateEntityByName( classname );
	m_fChildIsValid = pChild != NULL;
	if ( !pChild )
	{
		ALERT( at_error, "%s \"%s\": there is no monster \"%s\"\n", GetClassname(), GetTargetname(), classname );
		return;
	}

	MonsterHull( classname, m_vecChildMins, m_vecChildMaxs );
	EntityTemplates_Inherit( pChild, this );
	ApplyChildKeys( pChild, true );
	if ( const CBaseMonster *pMonster = pChild->MyMonsterPointer( ))
	{
		if ( pMonster->m_vecCustomMins != g_vecZero ) m_vecChildMins = pMonster->m_vecCustomMins;
		if ( pMonster->m_vecCustomMaxs != g_vecZero ) m_vecChildMaxs = pMonster->m_vecCustomMaxs;
	}
	if ( !FStringNull( pChild->pev->model ))
		PRECACHE_MODEL( STRING( pChild->pev->model ));
	{
		CTemplateScope scope( pChild );
		EntityTemplates_Precache( pChild );
		pChild->Precache();
	}
	REMOVE_ENTITY( pChild->edict( ));
}

CBaseEntity *CMonsterMaker::FindBlocker( const Vector &origin )
{
	const bool autoSize = FBitSet( pev->spawnflags, SF_MONSTERMAKER_AUTOSIZE );
	Vector mins = origin + ( autoSize ? Vector( m_vecChildMins.x, m_vecChildMins.y, 0 ) : Vector( -34, -34, 0 ));
	Vector maxs = origin + ( autoSize ? m_vecChildMaxs : Vector( 34, 34, 0 ));

	if ( !FBitSet( pev->spawnflags, SF_MONSTERMAKER_NO_GROUND_CHECK ))
	{
		// Now that I'm activated, any breakables, etc should be out from under me. A place of its own can be another one each time.
		if ( !m_flGround || !FStringNull( m_iszPlace ))
		{
			TraceResult tr;
			UTIL_TraceLine( origin, origin - Vector( 0, 0, 2048 ), ignore_monsters, edict(), &tr );
			m_flGround = tr.vecEndPos.z;
		}
		mins.z = m_flGround;
	}

	CBaseEntity *pList[16];
	const int count = UTIL_EntitiesInBox( pList, ARRAYSIZE( pList ), mins, maxs, FL_CLIENT|FL_MONSTER );
	for ( int i = 0; i < count; i++ )
	{
		if ( pList[i]->pev->deadflag != DEAD_DEAD )
			return pList[i];
	}
	return NULL;
}

CMonsterMaker::Result CMonsterMaker::FindPlace( Vector &origin, Vector &angles )
{
	const char *place = FStringNull( m_iszPlace ) ? "" : STRING( m_iszPlace );
	origin = GetAbsOrigin();
	angles = GetAbsAngles();

	if ( place[0] == '@' && place[1] )
	{
		// any of the free places
		CBaseEntity *pSpot = NULL, *pChosen = NULL;
		int free = 0;
		bool found = false;
		while (( pSpot = UTIL_FindEntityByTargetname( pSpot, place + 1 )) != NULL )
		{
			found = true;
			if ( !FindBlocker( pSpot->GetAbsOrigin( )) && RANDOM_LONG( 0, free++ ) == 0 )
				pChosen = pSpot;
		}
		if ( !pChosen )
			return found ? Result::Blocked : Result::BadPlace;
		origin = pChosen->GetAbsOrigin();
		angles = pChosen->GetAbsAngles();
	}
	else
	{
		if ( !TryCalcLocus_Place( this, m_hActivator, m_iszPlace, origin ))
			return Result::BadPlace;

		if ( CBaseEntity *pBlocker = FindBlocker( origin ))
		{
			ALERT( at_aiconsole, "%s \"%s\": %s is in the way\n", GetClassname(), GetTargetname(), pBlocker->GetClassname( ));
			CBaseMonster *pMonster = pBlocker->MyMonsterPointer();
			if ( m_iBlockerMovesAway && pMonster && !pBlocker->IsPlayer( ))
			{
				CBaseMonster::spot_params_t params;
				params.minDist = Q_max( m_vecChildMaxs.x * 1.5f, 64.0f );
				params.maxDist = 256.0f;
				params.activity = m_iBlockerMovesAway == 2 ? ACT_RUN : ACT_WALK;
				pMonster->SuggestSchedule( SCHED_MOVE_AWAY_FROM_SPOT, NULL, params );	// it stands at the spot
			}
			return Result::Blocked;
		}
	}

	TurnTo( origin, angles );
	return Result::Spawned;
}

void CMonsterMaker::TurnTo( const Vector &origin, Vector &angles )
{
	Vector target;
	bool hasTarget = false;

	if ( FBitSet( pev->spawnflags, SF_MONSTERMAKER_FACE_PLAYER ) || FStrEq( STRING( m_iszFacePosition ), "*player" ))
	{
		float nearest = 0.0f;
		for ( int i = 1; i <= gpGlobals->maxClients; i++ )
		{
			CBaseEntity *pPlayer = UTIL_PlayerByIndex( i );
			if ( !pPlayer || !pPlayer->IsAlive( ))
				continue;
			const float distance = ( pPlayer->GetAbsOrigin() - origin ).Length();
			if ( hasTarget && distance >= nearest )
				continue;
			target = pPlayer->GetAbsOrigin();
			nearest = distance;
			hasTarget = true;
		}
	}
	else if ( !FStringNull( m_iszFacePosition ))
		hasTarget = TryCalcLocus_Position( this, m_hActivator, STRING( m_iszFacePosition ), target );

	if ( hasTarget )
		angles = Vector( 0, UTIL_VecToYaw( target - origin ), 0 );
	if ( m_iYawDeviation > 0 )
		angles.y = anglemod( angles.y + RANDOM_LONG( -m_iYawDeviation, m_iYawDeviation ));
}

CBaseEntity *CMonsterMaker::SpawnMonster( const Vector &origin, const Vector &angles )
{
	CBaseEntity *pChild = m_fChildIsValid ? CreateEntityByName( STRING( m_iszMonsterClassname )) : NULL;
	if ( !pChild )
		return NULL;

	entvars_t *pevCreate = pChild->pev;
	pChild->SetAbsOrigin( origin );
	pChild->SetAbsAngles( angles );
	pChild->m_fSetAngles = TRUE;
	pevCreate->body = pev->body;
	pevCreate->skin = pev->skin;
	pevCreate->scale = pev->scale;
	pevCreate->health = pev->health;

	SetBits( pevCreate->spawnflags, SF_MONSTER_FALL_TO_GROUND | ( pev->spawnflags & SF_MONSTERMAKER_SAME_FLAGS ));

	static const int FLAGS[][2] =
	{
		{ SF_MONSTERMAKER_MONSTERCLIP, SF_MONSTER_HITMONSTERCLIP },	// Children hit monsterclip brushes
		{ SF_MONSTERMAKER_PRISONER, SF_MONSTER_PRISONER },
		{ SF_MONSTERMAKER_PREDISASTER, SF_MONSTER_PREDISASTER },
		{ SF_MONSTERMAKER_NO_WPN_DROP, SF_MONSTER_NO_WPN_DROP },
		{ SF_MONSTERMAKER_PROVOKED, SF_MONSTER_WAIT_UNTIL_PROVOKED },
	};
	for ( const auto &pair : FLAGS )
	{
		if ( FBitSet( pev->spawnflags, pair[0] ))
			SetBits( pevCreate->spawnflags, pair[1] );
	}
	if ( m_fGag )
		SetBits( pevCreate->spawnflags, SF_MONSTER_GAG );

	//LRC - custom monster behaviour
	if ( CBaseMonster *pMonster = pChild->MyMonsterPointer( ))
	{
		if ( m_iClass )	// otherwise that of its template
			pMonster->m_iClass = m_iClass;
		pMonster->m_iPlayerReact = m_iPlayerReact;
	}

	EntityTemplates_Inherit( pChild, this );
	ApplyChildKeys( pChild, false );
	if ( DispatchSpawn( ENT( pevCreate )) < 0 )
	{
		if ( !FBitSet( pevCreate->flags, FL_KILLME ))
			UTIL_Remove( pChild );
		return NULL;
	}
	pevCreate->owner = edict();
	pevCreate->effects |= pev->effects & ~EF_NODRAW;

	if ( m_fChangeRenderMode )
	{
		pevCreate->rendermode = pev->rendermode;
		pevCreate->renderamt = pev->renderamt;
		pevCreate->rendercolor = pev->rendercolor;
		pevCreate->renderfx = pev->renderfx;
	}

	if ( !FStringNull( pev->netname ) )
	{
		// if I have a netname (overloaded), give the child monster that name as a targetname
		pevCreate->targetname = pev->netname;
	}

	m_cLiveChildren++;// count this monster
	m_cNumMonsters--;

	if ( m_cNumMonsters == 0 )
	{
		// Disable this forever.  Don't kill it because it still gets death notices
		SetThink( NULL );
		SetUse( NULL );
	}

	// If I have a target, fire!
	if ( !FStringNull ( pev->target ) )
	{
		CBaseEntity *pActivator = this;
		switch ( m_iTargetActivator )
		{
		case ACTIVATOR_NONE: pActivator = NULL; break;
		case ACTIVATOR_MONSTER: pActivator = pChild; break;
		case ACTIVATOR_FORWARD: pActivator = m_hActivator; break;
		default: break;
		}
		// delay already overloaded for this entity, so can't call SUB_UseTargets()
		UTIL_FireTargets( STRING(pev->target), pActivator, this, USE_TOGGLE, 0 );
	}
	return pChild;
}

void CMonsterMaker::SpawnDelayed( const Vector &origin, const Vector &angles )
{
	m_iDelayed--;
	SpawnMonster( origin, angles );
}

void CMonsterMaker::PlayWarpball( const warpball_t *pWarpball, const Vector &origin, const Vector &center )
{
	if ( pWarpball )
	{
		Vector place = center;
		if ( pev->impulse < 0 )
			place = origin;
		else if ( pev->impulse == 0 && pWarpball->hasShift )
			place = origin + Vector( 0, 0, pWarpball->verticalShift );
		Warpballs_Play( *pWarpball, place, this );
		return;
	}

	CBaseEntity *pEntity = UTIL_FindEntityByTargetname( NULL, STRING( m_iszWarpball ));
	if ( pEntity && FClassnameIs( pEntity, "env_warpball" ))
		static_cast<CEnvWarpBall *>( pEntity )->PlayAt( pev->impulse < 0 ? origin : center, this );
	else
		ALERT( at_error, "%s \"%s\": there is neither a warpball template nor an env_warpball \"%s\"\n", GetClassname(), GetTargetname(), STRING( m_iszWarpball ));
}

//=========================================================
// MakeMonster-  this is the code that drops the monster
//=========================================================
CMonsterMaker::Result CMonsterMaker::MakeMonster( void )
{
	if ( !m_fChildIsValid )
		return Result::Failed;
	if ( m_iMaxLiveChildren > 0 && m_cLiveChildren + m_iDelayed >= m_iMaxLiveChildren )
	{// not allowed to make a new one yet. Too many live ones out right now.
		return Result::Limit;
	}
	if ( m_cNumMonsters > 0 && m_iDelayed >= m_cNumMonsters )
		return Result::Limit;	// the last ones are already on their way

	Vector origin, angles;
	const Result place = FindPlace( origin, angles );
	if ( place != Result::Spawned )
		return place;

	const warpball_t *pWarpball = Warpballs_Find( m_iszWarpball, STRING( m_iszMonsterClassname ));
	const float delay = m_flSpawnDelay == 0.0f && pWarpball ? pWarpball->spawnDelay : m_flSpawnDelay;
	Vector center = origin + ( m_vecChildMins + m_vecChildMaxs ) * 0.5f;

	if ( delay <= 0.0f )
	{
		CBaseEntity *pChild = SpawnMonster( origin, angles );
		if ( !pChild )
			return Result::Failed;
		center = pChild->Center();
	}
	else
	{
		CBaseEntity *pHull = CreateEntityByName( "monstermaker_hull" );
		if ( !pHull )
			return Result::Failed;
		const bool autoSize = FBitSet( pev->spawnflags, SF_MONSTERMAKER_AUTOSIZE );
		pHull->pev->solid = SOLID_BBOX;
		pHull->pev->movetype = MOVETYPE_NONE;
		pHull->pev->flags |= FL_MONSTER;	// blocks other monstermakers
		pHull->pev->effects |= EF_NODRAW;
		pHull->pev->owner = edict();
		pHull->SetAbsAngles( angles );
		UTIL_SetSize( pHull->pev, autoSize ? m_vecChildMins : Vector( -34, -34, 0 ), autoSize ? m_vecChildMaxs : Vector( 34, 34, 72 ));
		UTIL_SetOrigin( pHull, origin );
		pHull->pev->nextthink = gpGlobals->time + delay;
		m_iDelayed++;
	}

	if ( !FStringNull( m_iszWarpball ))
		PlayWarpball( pWarpball, origin, center );
	return Result::Spawned;
}

//=========================================================
// CyclicUse - drops one monster from the monstermaker
// each time we call this.
//=========================================================
void CMonsterMaker::CyclicUse ( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	m_hActivator = pActivator;
	if ( MakeMonster() == Result::Blocked && FBitSet( pev->spawnflags, SF_MONSTERMAKER_BACKLOG ))
	{
		m_iBacklog++;
		pev->nextthink = gpGlobals->time + ( m_flDelayAfterBlocked > 0.0f ? m_flDelayAfterBlocked : m_flDelay );
	}
}

// makes the monsters that had no place when they were requested
void CMonsterMaker::BacklogThink( void )
{
	const Result result = MakeMonster();
	if ( result == Result::Spawned || result == Result::Failed )
		m_iBacklog--;
	if ( m_iBacklog > 0 )
		pev->nextthink = gpGlobals->time + ( result == Result::Blocked && m_flDelayAfterBlocked > 0.0f ? m_flDelayAfterBlocked : Q_max( m_flDelay, 0.1f ));
}

//=========================================================
// ToggleUse - activates/deactivates the monster maker
//=========================================================
void CMonsterMaker :: ToggleUse ( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( !ShouldToggle( useType, m_fActive ) )
		return;

	m_hActivator = pActivator;
	if ( m_fActive )
	{
		m_fActive = FALSE;
		SetThink( NULL );
	}
	else
	{
		m_fActive = TRUE;
		SetThink( &CMonsterMaker::MakerThink );
	}

	pev->nextthink = gpGlobals->time;
}

//=========================================================
// MakerThink - creates a new monster every so often
//=========================================================
void CMonsterMaker :: MakerThink ( void )
{
	pev->nextthink = gpGlobals->time + m_flDelay;

	const Result result = MakeMonster();
	if ( result == Result::Blocked && m_flDelayAfterBlocked > 0.0f )
		pev->nextthink = gpGlobals->time + m_flDelayAfterBlocked;
	else if ( result == Result::Failed )
		SetThink( NULL );	// it won't work the next time either
}


//=========================================================
//=========================================================
void CMonsterMaker :: DeathNotice ( entvars_t *pevChild )
{
	// ok, we've gotten the deathnotice from our child, now clear out its owner if we don't want it to fade.
	m_cLiveChildren--;

	if ( !m_fFadeChildren )
	{
		pevChild->owner = NULL;
	}

	if ( !FStringNull( m_iszFireOnDeathNotice ))
		UTIL_FireTargets( m_iszFireOnDeathNotice, this, this, USE_TOGGLE );
}



