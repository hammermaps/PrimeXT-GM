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
/*

===== bmodels.cpp ========================================================

  spawn, think, and use functions for entities that use brush models

*/
#include "func_break.h"
#include "user_messages.h"
#include "fx_flags.h"
#include "entity_sounds.h"
#include "game.h"
#include "monsters.h"

extern DLL_GLOBAL Vector		g_vecAttackDir;

// =================== FUNC_Breakable ==============================================

// Just add more items to the bottom of this array and they will automagically be supported
// This is done instead of just a classname in the FGD so we can control which entities can
// be spawned, and still remain fairly flexible
const char *CBreakable::pSpawnObjects[MAX_SPAWN_OBJECTS] =
{
	NULL,				// 0
	"item_battery",		// 1
	"item_healthkit",	// 2
	"weapon_9mmhandgun",// 3
	"ammo_9mmclip",		// 4
	"weapon_9mmAR",		// 5
	"ammo_9mmAR",		// 6
	"ammo_ARgrenades",	// 7
	"weapon_shotgun",	// 8
	"ammo_buckshot",	// 9
	"weapon_crossbow",	// 10
	"ammo_crossbow",	// 11
	"weapon_357",		// 12
	"ammo_357",			// 13
	"weapon_rpg",		// 14
	"ammo_rpgclip",		// 15
	"ammo_gaussclip",	// 16
	"weapon_handgrenade",// 17
	"weapon_tripmine",	// 18
	"weapon_satchel",	// 19
	"weapon_snark",		// 20
	"weapon_hornetgun",	// 21
	"weapon_crowbar",	// 22
	"weapon_pipewrench",// 23
	"weapon_sniperrifle",// 24
	"ammo_762",			// 25
	"weapon_knife",		// 26
	"weapon_m249",		// 27
	"weapon_penguin",	// 28
	"ammo_556",			// 29
	"weapon_sporelauncher",// 30
	"weapon_displacer",	// 31
	"ammo_9mmbox",		// 32
	"weapon_uzi",		// 33
	"weapon_uziakimbo",	// 34
	"weapon_eagle",		// 35
	"weapon_grapple",	// 36
	"weapon_medkit",	// 37
	"item_suit",		// 38
};

void CBreakable::KeyValue( KeyValueData* pkvd )
{
	// UNDONE_WC: explicitly ignoring these fields, but they shouldn't be in the map file!
	if (FStrEq(pkvd->szKeyName, "explosion"))
	{
		if (!stricmp(pkvd->szValue, "directed") || !strcmp(pkvd->szValue, "1"))
			m_Explosion = expDirected;
		else if (!stricmp(pkvd->szValue, "random"))
			m_Explosion = expRandom;
		else
			m_Explosion = expRandom;

		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "material"))
	{
		int i = atoi( pkvd->szValue);

		// 0:glass, 1:metal, 2:flesh, 3:wood

		if ((i < 0) || (i >= matLastMaterial))
			m_Material = matWood;
		else
			m_Material = (Materials)i;
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "deadmodel"))
	{
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "shards"))
	{
//		m_iShards = atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "gibmodel") )
	{
		m_iszGibModel = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "spawnobject") )
	{
		int object = atoi( pkvd->szValue );
		if ( object > 0 && object < ARRAYSIZE(pSpawnObjects) )
			m_iszSpawnObject = MAKE_STRING( pSpawnObjects[object] );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "explodemagnitude") )
	{
		ExplosionSetMagnitude( atoi( pkvd->szValue ) );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "spawnobject_name" ))
	{
		m_iszSpawnObject = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "m_iGibs" ))
	{
		m_iGibs = Q_atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "gibscale" ))
	{
		m_flGibScale = Q_atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "whenhit" ))
	{
		m_iszWhenHit = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "target_activator" ))
	{
		m_iTargetActivator = Q_atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "damagetype" ))
	{
		m_bitsAcceptedDamage = Q_atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "switch_texture_when_damaged" ))
	{
		m_fDamagedTexture = Q_atoi( pkvd->szValue ) != 0;
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "spark_when_hit" ))
	{
		m_fSparkWhenHit = Q_atoi( pkvd->szValue ) != 0;
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "lip") )
		pkvd->fHandled = TRUE;
	else
		BaseClass::KeyValue( pkvd );
}


//
// func_breakable - bmodel that breaks into pieces after taking damage
//
LINK_ENTITY_TO_CLASS( func_breakable, CBreakable );

BEGIN_DATADESC( CBreakable )
	DEFINE_FIELD( m_Material, FIELD_INTEGER ),
	DEFINE_FIELD( m_Explosion, FIELD_INTEGER ),
	DEFINE_FIELD( m_angle, FIELD_FLOAT ),
	DEFINE_FIELD( m_iszGibModel, FIELD_STRING ),
	DEFINE_FIELD( m_iszSpawnObject, FIELD_STRING ),
	DEFINE_KEYFIELD( m_iGibs, FIELD_INTEGER, "m_iGibs" ),
	DEFINE_KEYFIELD( m_flGibScale, FIELD_FLOAT, "gibscale" ),
	DEFINE_KEYFIELD( m_iszWhenHit, FIELD_STRING, "whenhit" ),
	DEFINE_FIELD( m_hHitProxy, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hKiller, FIELD_EHANDLE ),
	DEFINE_KEYFIELD( m_iTargetActivator, FIELD_INTEGER, "target_activator" ),
	DEFINE_KEYFIELD( m_bitsAcceptedDamage, FIELD_INTEGER, "damagetype" ),
	DEFINE_KEYFIELD( m_fDamagedTexture, FIELD_BOOLEAN, "switch_texture_when_damaged" ),
	DEFINE_KEYFIELD( m_fSparkWhenHit, FIELD_BOOLEAN, "spark_when_hit" ),
	DEFINE_FUNCTION( BreakTouch ),
	DEFINE_FUNCTION( Die ),
END_DATADESC()

void CBreakable::Spawn( void )
{
	Precache( );    

	if( FBitSet( pev->spawnflags, SF_BREAK_TRIGGER_ONLY ) )
		pev->takedamage	= DAMAGE_NO;
	else
		pev->takedamage	= DAMAGE_YES;
  
	const bool passable = FBitSet( pev->spawnflags, SF_BREAK_NOT_SOLID ) && !IsPushable();

	pev->solid = passable ? SOLID_NOT : SOLID_BSP;
	pev->movetype = MOVETYPE_PUSH;
	if( pev->max_health <= 0.0f )
		pev->max_health = pev->health;

	SET_MODEL( edict(), GetModel() );//set size and link into world.

	m_angle = GetLocalAngles().y;
	SetLocalAngles( g_vecZero );

	// g-cont. we need to reapply origin
	UTIL_SetOrigin( this, GetLocalOrigin() );

	// HACK:  matGlass can receive decals, we need the client to know about this
	//  so use class to store the material flag
	if( m_Material == matGlass )
	{
		pev->playerclass = 1;
	}

	SetTouch( &CBreakable::BreakTouch );
	if ( FBitSet( pev->spawnflags, SF_BREAK_TRIGGER_ONLY ) )		// Only break on trigger
		SetTouch( NULL );

	// Flag unbreakable glass as "worldbrush" so it will block ALL tracelines
	if ( !IsBreakable() && pev->rendermode != kRenderNormal )
		pev->flags |= FL_WORLDBRUSH;

	if( IsPushable() || passable ) return;

	if( m_hParent )
		m_pUserData = WorldPhysic->CreateKinematicBodyFromEntity( this );
	else m_pUserData = WorldPhysic->CreateStaticBodyFromEntity( this );
}

const char *CBreakable::pSoundsWood[] = 
{
	"debris/wood1.wav",
	"debris/wood2.wav",
	"debris/wood3.wav",
};

const char *CBreakable::pSoundsFlesh[] = 
{
	"debris/flesh1.wav",
	"debris/flesh2.wav",
	"debris/flesh3.wav",
	"debris/flesh5.wav",
	"debris/flesh6.wav",
	"debris/flesh7.wav",
};

const char *CBreakable::pSoundsMetal[] = 
{
	"debris/metal1.wav",
	"debris/metal2.wav",
	"debris/metal3.wav",
};

const char *CBreakable::pSoundsConcrete[] = 
{
	"debris/concrete1.wav",
	"debris/concrete2.wav",
	"debris/concrete3.wav",
};


const char *CBreakable::pSoundsGlass[] = 
{
	"debris/glass1.wav",
	"debris/glass2.wav",
	"debris/glass3.wav",
};

const char **CBreakable::MaterialSoundList( Materials precacheMaterial, int &soundCount )
{
	const char	**pSoundList = NULL;

    switch ( precacheMaterial ) 
	{
	case matWood:
		pSoundList = pSoundsWood;
		soundCount = ARRAYSIZE(pSoundsWood);
		break;
	case matFlesh:
		pSoundList = pSoundsFlesh;
		soundCount = ARRAYSIZE(pSoundsFlesh);
		break;
	case matComputer:
	case matUnbreakableGlass:
	case matGlass:
		pSoundList = pSoundsGlass;
		soundCount = ARRAYSIZE(pSoundsGlass);
		break;

	case matMetal:
		pSoundList = pSoundsMetal;
		soundCount = ARRAYSIZE(pSoundsMetal);
		break;

	case matCinderBlock:
	case matRocks:
		pSoundList = pSoundsConcrete;
		soundCount = ARRAYSIZE(pSoundsConcrete);
		break;
	
	
	case matCeilingTile:
	case matNone:
	default:
		soundCount = 0;
		break;
	}

	return pSoundList;
}

void CBreakable::MaterialSoundPrecache( Materials precacheMaterial )
{
	const char	**pSoundList;
	int			i, soundCount = 0;

	pSoundList = MaterialSoundList( precacheMaterial, soundCount );

	for ( i = 0; i < soundCount; i++ )
	{
		PRECACHE_SOUND( (char *)pSoundList[i] );
	}
}

void CBreakable::MaterialSoundRandom( edict_t *pEdict, Materials soundMaterial, float volume )
{
	const char	**pSoundList;
	int			soundCount = 0;

	pSoundList = MaterialSoundList( soundMaterial, soundCount );

	if ( soundCount )
		EMIT_SOUND( pEdict, CHAN_BODY, pSoundList[ RANDOM_LONG(0,soundCount-1) ], volume, 1.0 );
}


static const sound_script_default_t SOUND_WOOD = { "Breakable.Wood", CHAN_VOICE,
	{ "debris/wood1.wav", "debris/wood2.wav", "debris/wood3.wav" } };
static const sound_script_default_t SOUND_FLESH = { "Breakable.Flesh", CHAN_VOICE,
	{ "debris/flesh1.wav", "debris/flesh2.wav", "debris/flesh3.wav", "debris/flesh5.wav", "debris/flesh6.wav", "debris/flesh7.wav" } };
static const sound_script_default_t SOUND_METAL = { "Breakable.Metal", CHAN_VOICE,
	{ "debris/metal1.wav", "debris/metal3.wav" } };
static const sound_script_default_t SOUND_CONCRETE = { "Breakable.Concrete", CHAN_VOICE,
	{ "debris/concrete1.wav", "debris/concrete2.wav", "debris/concrete3.wav" } };
static const sound_script_default_t SOUND_GLASS = { "Breakable.Glass", CHAN_VOICE,
	{ "debris/glass1.wav", "debris/glass2.wav", "debris/glass3.wav" } };
static const sound_script_default_t SOUND_COMPUTER = { "Breakable.Computer", CHAN_VOICE,
	{ "debris/glass1.wav", "debris/glass2.wav", "debris/glass3.wav", "debris/metal1.wav", "debris/metal3.wav" } };
static const sound_script_default_t SOUND_BUST_WOOD = { "Breakable.BustWood", CHAN_VOICE,
	{ "debris/bustcrate1.wav", "debris/bustcrate2.wav" } };
static const sound_script_default_t SOUND_BUST_FLESH = { "Breakable.BustFlesh", CHAN_VOICE,
	{ "debris/bustflesh1.wav", "debris/bustflesh2.wav" } };
static const sound_script_default_t SOUND_BUST_METAL = { "Breakable.BustMetal", CHAN_VOICE,
	{ "debris/bustmetal1.wav", "debris/bustmetal2.wav" } };
static const sound_script_default_t SOUND_BUST_COMPUTER = { "Breakable.BustComputer", CHAN_VOICE,
	{ "debris/bustmetal1.wav", "debris/bustmetal2.wav" } };
static const sound_script_default_t SOUND_BUST_GLASS = { "Breakable.BustGlass", CHAN_VOICE,
	{ "debris/bustglass1.wav", "debris/bustglass2.wav" } };
static const sound_script_default_t SOUND_BUST_CONCRETE = { "Breakable.BustConcrete", CHAN_VOICE,
	{ "debris/bustconcrete1.wav", "debris/bustconcrete2.wav" } };
static const sound_script_default_t SOUND_BUST_ROCKS = { "Breakable.BustRocks", CHAN_VOICE,
	{ "debris/bustconcrete1.wav", "debris/bustconcrete2.wav" } };
static const sound_script_default_t SOUND_BUST_CEILING = { "Breakable.BustCeiling", CHAN_VOICE,
	{ "debris/bustceiling.wav" } };
static const sound_script_default_t SOUND_SPARK = { "Breakable.Spark", CHAN_VOICE,
	{ "buttons/spark5.wav", "buttons/spark6.wav" }, PITCH_NORM, { 0.7f, 1.0f } };

struct breakable_sounds_t
{
	const sound_script_default_t	*damage;
	const sound_script_default_t	*bust;
};

static breakable_sounds_t GetBreakableSounds( Materials material )
{
	switch( material )
	{
	case matWood:		return { &SOUND_WOOD, &SOUND_BUST_WOOD };
	case matFlesh:		return { &SOUND_FLESH, &SOUND_BUST_FLESH };
	case matMetal:		return { &SOUND_METAL, &SOUND_BUST_METAL };
	case matComputer:	return { &SOUND_COMPUTER, &SOUND_BUST_COMPUTER };
	case matGlass:		return { &SOUND_GLASS, &SOUND_BUST_GLASS };
	case matUnbreakableGlass:	return { &SOUND_GLASS, nullptr };
	case matCinderBlock:	return { &SOUND_CONCRETE, &SOUND_BUST_CONCRETE };
	case matRocks:		return { &SOUND_CONCRETE, &SOUND_BUST_ROCKS };
	case matCeilingTile:	return { nullptr, &SOUND_BUST_CEILING };
	default:			return { nullptr, nullptr };
	}
}

void CBreakable::PrecacheSounds( Materials material )
{
	const breakable_sounds_t sounds = GetBreakableSounds( material );

	if( sounds.damage )
		PrecacheSoundScript( *sounds.damage );
	if( sounds.bust )
		PrecacheSoundScript( *sounds.bust );
	if( material == matComputer )
		PrecacheSoundScript( SOUND_SPARK );

	MaterialSoundPrecache( material );	// gibs
}

// shards when the object takes damage
void CBreakable::DamageSound( CBaseEntity *pEntity, Materials material )
{
	const breakable_sounds_t sounds = GetBreakableSounds( material );
	if( !sounds.damage )
		return;

	sound_modifier_t modifier;
	modifier.volumeScale = RANDOM_FLOAT( 0.75f, 1.0f );
	if( !RANDOM_LONG( 0, 2 ))
		modifier.pitchScale = RANDOM_LONG( 95, 129 ) / 100.0f;

	pEntity->EmitSoundScript( sounds.damage->name, modifier );
}

// the more negative the health, the louder the sound
void CBreakable::BreakSound( CBaseEntity *pEntity, Materials material )
{
	const breakable_sounds_t sounds = GetBreakableSounds( material );
	if( !sounds.bust )
		return;

	int pitch = RANDOM_LONG( 95, 124 );
	if( pitch > 97 && pitch < 103 )
		pitch = 100;

	sound_modifier_t modifier;
	modifier.volumeScale = Q_min( RANDOM_FLOAT( 0.85f, 1.0f ) + fabs( pEntity->pev->health ) / 100.0f, 1.0f );
	modifier.pitchScale = pitch / 100.0f;
	pEntity->EmitSoundScript( sounds.bust->name, modifier );
}

const char *CBreakable::GibModel( Materials material )
{
	switch (material) 
	{
	case matWood:
		return "models/woodgibs.mdl";
	case matFlesh:
		return "models/fleshgibs.mdl";
	case matComputer:
		return "models/computergibs.mdl";

	case matUnbreakableGlass:
	case matGlass:
		return "models/glassgibs.mdl";
	case matMetal:
		return "models/metalplategibs.mdl";
	case matCinderBlock:
		return "models/cindergibs.mdl";
	case matRocks:
		return "models/rockgibs.mdl";
	case matCeilingTile:
		return "models/ceilinggibs.mdl";
	}
	return "models/woodgibs.mdl";
}

int CBreakable::GibFlags( Materials material )
{
	switch (material)
	{
	case matGlass:
		return BREAK_GLASS;

	case matWood:
		return BREAK_WOOD;

	case matComputer:
	case matMetal:
		return BREAK_METAL;

	case matFlesh:
		return BREAK_FLESH;

	case matRocks:
	case matCinderBlock:
		return BREAK_CONCRETE;
	}
	return 0;
}

void CBreakable::Precache( void )
{
	const char *pGibName = GibModel( m_Material );

	PrecacheSounds( m_Material );
	if ( m_iszGibModel )
		pGibName = STRING(m_iszGibModel);

	m_idShard = PRECACHE_MODEL( (char *)pGibName );

	// Precache the spawn item's data
	if ( m_iszSpawnObject )
		UTIL_PrecacheOther( (char *)STRING( m_iszSpawnObject ) );
}


void CBreakable::BreakTouch( CBaseEntity *pOther )
{
	float flDamage;
	entvars_t*	pevToucher = pOther->pev;
	
	// only players can break these right now
	if ( !pOther->IsPlayer() || !IsBreakable() )
	{
		return;
	}

	if ( FBitSet ( pev->spawnflags, SF_BREAK_TOUCH ) )
	{// can be broken when run into 
		flDamage = pevToucher->velocity.Length() * 0.01;

		if (flDamage >= pev->health)
		{
			SetTouch( NULL );
			TakeDamage(pevToucher, pevToucher, flDamage, DMG_CRUSH);

			// do a little damage to player if we broke glass or computer
			pOther->TakeDamage( pev, pev, flDamage/4, DMG_SLASH );
		}
	}

	if ( FBitSet ( pev->spawnflags, SF_BREAK_PRESSURE ) && pevToucher->absmin.z >= pev->maxs.z - 2 )
	{// can be broken when stood upon
		
		// play creaking sound here.
		DamageSound( this, m_Material );

		SetThink( &CBreakable::Die );
		SetTouch( NULL );
		
		if ( m_flDelay == 0 )
		{// !!!BUGBUG - why doesn't zero delay work?
			m_flDelay = 0.1;
		}
		SetNextThink( m_flDelay );
	}
}


//
// Smash the our breakable object
//

// Break when triggered
void CBreakable::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( IsBreakable() )
	{
		Vector angles = GetLocalAngles();
		angles.y = m_angle;
		SetLocalAngles( angles );
		UTIL_MakeVectors( GetLocalAngles( ));
		g_vecAttackDir = gpGlobals->v_forward;

		m_hKiller = pActivator;
		Die();
	}
}


void CBreakable::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType )
{
	// random spark if this is a 'computer' object
	if (RANDOM_LONG(0,1) )
	{
		switch( m_Material )
		{
			case matComputer:
			{
				UTIL_Sparks( ptr->vecEndPos );

				EmitSoundScript( "Breakable.Spark" );
			}
			break;
			
			case matUnbreakableGlass:
				UTIL_Ricochet( ptr->vecEndPos, RANDOM_FLOAT(0.5,1.5) );
			break;
		}
	}

	if( m_fSparkWhenHit && m_Material != matComputer && RANDOM_LONG( 0, 1 ))
	{
		UTIL_Sparks( ptr->vecEndPos );
		EmitSoundScript( "Breakable.Spark" );
	}

	if( !FStringNull( m_iszWhenHit ))
	{
		// targets can ask it for the place and the direction
		if( m_hHitProxy == NULL )
			m_hHitProxy = CBaseEntity::Create( "info_target", ptr->vecEndPos, g_vecZero );

		CBaseEntity *pProxy = m_hHitProxy;
		if( pProxy )
		{
			Vector dir = vecDir;
			if( FBitSet( pev->spawnflags, SF_BREAK_INVERT_HIT ))
			{
				dir.x = -dir.x;
				dir.y = -dir.y;
			}
			UTIL_SetOrigin( pProxy, ptr->vecEndPos );
			pProxy->SetAbsVelocity( dir );
			pProxy->SetAbsAngles( UTIL_VecToAngles( dir ));
			UTIL_FireTargets( m_iszWhenHit, pProxy, this, USE_TOGGLE, 0 );
		}
	}

	CBaseDelay::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
}

//=========================================================
// Special takedamage for func_breakable. Allows us to make
// exceptions that are breakable-specific
// bitsDamageType indicates the type of damage sustained ie: DMG_CRUSH
//=========================================================
int CBreakable :: TakeDamage( entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType )
{
	Vector	vecTemp;

	if( FBitSet( pev->spawnflags, SF_BREAK_EXPLOSIVES_ONLY ) && !IsPushable() && !FBitSet( bitsDamageType, DMG_BLAST ))
		return 0;
	if( m_bitsAcceptedDamage && !FBitSet( bitsDamageType, m_bitsAcceptedDamage ))
		return 0;

	// if Attacker == Inflictor, the attack was a melee or other instant-hit attack.
	// (that is, no actual entity projectile was involved in the attack so use the shooter's origin). 
	if ( pevAttacker == pevInflictor )	
	{
		vecTemp = pevInflictor->origin - ( pev->absmin + ( pev->size * 0.5 ) );
		
		// if a client hit the breakable with a crowbar, and breakable is crowbar-sensitive, break it now.
		if ( FBitSet ( pevAttacker->flags, FL_CLIENT ) &&
				 FBitSet ( pev->spawnflags, SF_BREAK_CROWBAR ) && (bitsDamageType & DMG_CLUB))
			flDamage = pev->health;
	}
	else
	// an actual missile was involved.
	{
		vecTemp = pevInflictor->origin - ( pev->absmin + ( pev->size * 0.5 ) );
	}
	
	if (!IsBreakable() || pev->takedamage == DAMAGE_NO)	// "Trigger Only"
		return 0;

	// Breakables take double damage from the crowbar
	if ( bitsDamageType & DMG_CLUB )
		flDamage *= 2;

	// Boxes / glass / etc. don't take much poison damage, just the impact of the dart - consider that 10%
	if ( bitsDamageType & DMG_POISON )
		flDamage *= 0.1;

// this global is still used for glass and other non-monster killables, along with decals.
	g_vecAttackDir = vecTemp.Normalize();
		
// do the damage
	pev->health -= flDamage;
	if (pev->health <= 0)
	{
		m_hKiller = CBaseEntity::Instance( pevAttacker );
		Die();
		return 0;
	}
	UpdateDamagedTexture();

	// Make a shard noise each time func breakable is hit.
	// Don't play shard noise if cbreakable actually died.

	DamageSound( this, m_Material );

	return 1;
}


int CBreakable :: TakeHealth( float flHealth, int bitsDamageType )
{
	const int result = BaseClass::TakeHealth( flHealth, bitsDamageType );
	UpdateDamagedTexture();
	return result;
}

void CBreakable :: UpdateDamagedTexture( void )
{
	if( m_fDamagedTexture )
		pev->frame = ( pev->health <= pev->max_health * 0.5f ) ? 1 : 0;
}

// returns how many pieces could be made as PhysX bodies, see CGib::BecomeBody for the limits
static int ThrowBodyShards( const Vector &center, const Vector &size, const Vector &velocity, int modelIndex, int count, int flags, float scale )
{
	const int MAX_BODY_SHARDS = 16;	// for one object

	model_t *model = (model_t *)MODEL_HANDLE( modelIndex );
	if( !model || model->type != mod_studio || !WorldPhysic->Initialized( ))
		return 0;

	studiohdr_t *phdr = (studiohdr_t *)CBaseAnimating::GetModelPtr( modelIndex );
	int bodies = 1;
	if( phdr && phdr->numbodyparts > 0 )
		bodies = Q_max( 1, ((mstudiobodyparts_t *)((byte *)phdr + phdr->bodypartindex))->nummodels );

	const bool transparent = ( flags & BREAK_TYPEMASK ) == BREAK_GLASS || FBitSet( flags, BREAK_TRANS );
	const string_t name = ALLOC_STRING( model->name );
	int made = 0;

	for( ; made < Q_min( count, MAX_BODY_SHARDS ); made++ )
	{
		CGib *pGib = GetClassPtr( (CGib *)NULL );
		pGib->Spawn( STRING( name ));
		pGib->pev->body = RANDOM_LONG( 0, bodies - 1 );
		pGib->m_bloodColor = DONT_BLEED;
		pGib->m_cBloodDecals = 0;
		pGib->m_lifeTime = RANDOM_FLOAT( 6.0f, 10.0f );
		pGib->m_startFadeTime = gpGlobals->time + pGib->m_lifeTime + 5.0f;
		pGib->SetTouch( NULL );
		pGib->pev->scale = scale > 0.0f ? scale : 1.0f;
		if( transparent )
		{
			pGib->pev->rendermode = kRenderTransTexture;
			pGib->pev->renderamt = 128;
		}

		Vector origin = center;
		origin.x += RANDOM_FLOAT( -0.4f, 0.4f ) * size.x;
		origin.y += RANDOM_FLOAT( -0.4f, 0.4f ) * size.y;
		origin.z += RANDOM_FLOAT( -0.4f, 0.4f ) * size.z;
		UTIL_SetOrigin( pGib, origin );
		pGib->SetAbsVelocity( velocity + Vector( RANDOM_FLOAT( -100, 100 ), RANDOM_FLOAT( -100, 100 ), RANDOM_FLOAT( 0, 100 )));
		pGib->SetLocalAvelocity( Vector( RANDOM_FLOAT( -256, 256 ), RANDOM_FLOAT( -256, 256 ), RANDOM_FLOAT( -256, 256 )));
		pGib->BecomeBody();

		if( !pGib->IsRigidBody( ))
		{
			UTIL_Remove( pGib );
			break;
		}
	}

	return made;
}

void CBreakable :: ThrowGibs( const Vector &center, const Vector &size, const Vector &velocity, int model, int count, int flags, float scale )
{
	if( count < 0 )
		return;

	// the pieces next to a player are bodies, the others stay an effect of the client
	if( count == 0 )
		count = Q_max( 1, (int)(( size.x * size.y + size.y * size.z + size.z * size.x ) / ( 3.0f * 12.0f * 12.0f )));
	count = Q_min( count, 100 );
	count -= ThrowBodyShards( center, size, velocity, model, count, flags, scale );
	if( count <= 0 )
		return;

	MESSAGE_BEGIN( MSG_PVS, gmsgBreakModel, center );
		WRITE_COORD( center.x );
		WRITE_COORD( center.y );
		WRITE_COORD( center.z );
		WRITE_COORD( size.x );
		WRITE_COORD( size.y );
		WRITE_COORD( size.z );
		WRITE_COORD( velocity.x );
		WRITE_COORD( velocity.y );
		WRITE_COORD( velocity.z );
		WRITE_SHORT( model );
		WRITE_BYTE( Q_min( count, 255 ));	// 0 = the client decides
		WRITE_BYTE( flags );
		WRITE_SHORT( bound( 0, (int)( scale * BREAKMODEL_SCALE_UNIT ), 32767 ));
	MESSAGE_END();
}

void CBreakable::Die( void )
{
	Vector vecSpot;// shard origin
	Vector vecVelocity;// shard velocity
	CBaseEntity *pEntity = NULL;
	int gibFlags = GibFlags( m_Material );

	if( FBitSet( pev->spawnflags, SF_BREAK_SMOKE_TRAILS ))
		gibFlags |= BREAK_SMOKE;
	if( FBitSet( pev->spawnflags, SF_BREAK_TRANSPARENT_GIBS ))
		gibFlags |= BREAK_TRANS;

	pev->takedamage = DAMAGE_NO;
	pev->deadflag = DEAD_DEAD;

	CBreakable::BreakSound( this, m_Material );


	// tell owner ( if any ) that we're dead.This is mostly for PushableMaker functionality.
	CBaseEntity *pOwner = CBaseEntity::Instance( pev->owner );
	if ( pOwner )
	{
		pOwner->DeathNotice( pev );
	}    
		
	if( m_Explosion == expDirected )
	{
		vecVelocity = g_vecAttackDir * -100;	// the vector points to the attacker
	}
	else
	{
		vecVelocity.x = 0;
		vecVelocity.y = 0;
		vecVelocity.z = 0;
	}

	vecSpot = GetAbsOrigin() + (pev->mins + pev->maxs) * 0.5f;
	WorldPhysic->RemoveBody( edict() );	// the pieces must not start inside of it
	ThrowGibs( vecSpot, pev->size, vecVelocity, m_idShard, m_iGibs, gibFlags, m_flGibScale );

	float size = pev->size.x;
	if ( size < pev->size.y )
		size = pev->size.y;
	if ( size < pev->size.z )
		size = pev->size.z;

	// !!! HACK  This should work!
	// Build a box above the entity that looks like an 8 pixel high sheet
	Vector mins = pev->absmin;
	Vector maxs = pev->absmax;
	mins.z = pev->absmax.z;
	maxs.z += 8;

	// BUGBUG -- can only find 256 entities on a breakable -- should be enough
	CBaseEntity *pList[256];
	int count = UTIL_EntitiesInBox( pList, 256, mins, maxs, FL_ONGROUND );
	if ( count )
	{
		for ( int i = 0; i < count; i++ )
		{
			ClearBits( pList[i]->pev->flags, FL_ONGROUND );
			pList[i]->pev->groundentity = NULL;
		}
	}

	// Don't fire something that could fire myself
	pev->targetname = 0;

	pev->solid = SOLID_NOT;
	// Fire targets on break
	CBaseEntity *pActivator = NULL;
	if( m_iTargetActivator == activatorSelf )
		pActivator = this;
	else if( m_iTargetActivator == activatorAttacker )
		pActivator = m_hKiller;
	SUB_UseTargets( pActivator, USE_TOGGLE, 0 );

	SetThink( &CBaseEntity::SUB_Remove );
	SetNextThink( 0.1 );

	if ( m_iszSpawnObject )
		CBaseEntity::Create( (char *)STRING(m_iszSpawnObject), VecBModelOrigin(pev), GetAbsAngles(), edict() );


	if ( Explodable() )
	{
		ExplosionCreate( Center(), GetAbsAngles(), edict(), ExplosionMagnitude(), TRUE );
	}
}

BOOL CBreakable :: IsBreakable( void ) 
{ 
	return m_Material != matUnbreakableGlass;
}

const char *CBreakable :: DamageDecal( int bitsDamageType )
{
	switch (m_Material)
	{
		case matGlass:
		case matUnbreakableGlass:
			return "shot_glass";
		case matWood:
			return "shot_wood";
		case matMetal:
			return "shot_metal";
	}

	return CBaseEntity::DamageDecal( bitsDamageType );
}