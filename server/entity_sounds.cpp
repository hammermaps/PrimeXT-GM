/*
 * Sounds of entities by name, see game_shared/sound_scripts.h. The file sound/soundscripts.json can change them.
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "client.h"
#include "filesystem_utils.h"
#include "entity_sounds.h"
#include "entity_templates.h"

static const char *SOUND_SCRIPTS_FILE = "sound/soundscripts.json";
static CSoundScripts g_soundScripts;
static config::ErrorList g_soundScriptErrors;

const sound_script_default_t SOUND_NPC_9MM = { "NPC.9MM", CHAN_WEAPON, { "hgrunt/gr_mgun1.wav", "hgrunt/gr_mgun2.wav" } };
const sound_script_default_t SOUND_NPC_9MM_SINGLE = { "NPC.9MMSingle", CHAN_WEAPON, { "weapons/hks1.wav", "weapons/hks2.wav", "weapons/hks3.wav" } };
const sound_script_default_t SOUND_NPC_SNIPER = { "NPC.Sniper", CHAN_WEAPON, { "weapons/sniper_fire.wav" }, PITCH_NORM, 1.0f, 0.6f };
const sound_script_default_t SOUND_NPC_SHOTGUN = { "NPC.Shotgun", CHAN_WEAPON, { "weapons/sbarrel1.wav" } };
const sound_script_default_t SOUND_NPC_GRENADE_LAUNCH = { "NPC.GrenadeLaunch", CHAN_WEAPON, { "weapons/glauncher.wav" }, PITCH_NORM, 0.8f };
const sound_script_default_t SOUND_NPC_RELOAD = { "NPC.Reload", CHAN_WEAPON, { "hgrunt/gr_reload1.wav" } };
const sound_script_default_t SOUND_ITEM_PICKUP = { "Item.Pickup", CHAN_ITEM, { "items/gunpickup2.wav" } };
const sound_script_default_t SOUND_NPC_CRASH = { "NPC.Crash", CHAN_STATIC, { "weapons/mortarhit.wav" }, PITCH_NORM, 1.0f, 0.3f };
const sound_script_default_t SOUND_NPC_SPIT_TOUCH = { "NPC.SpitTouch", CHAN_VOICE, { "bullchicken/bc_acid1.wav" }, { 90, 110 } };
const sound_script_default_t SOUND_NPC_SPIT_HIT = { "NPC.SpitHit", CHAN_WEAPON, { "bullchicken/bc_spithit1.wav", "bullchicken/bc_spithit2.wav" }, { 90, 110 } };
const sound_script_default_t SOUND_NPC_ATTACK_HIT = { "NPC.AttackHit", CHAN_WEAPON,
	{ "zombie/claw_strike1.wav", "zombie/claw_strike2.wav", "zombie/claw_strike3.wav" }, { 95, 105 } };
const sound_script_default_t SOUND_NPC_ATTACK_MISS = { "NPC.AttackMiss", CHAN_WEAPON,
	{ "zombie/claw_miss1.wav", "zombie/claw_miss2.wav" }, { 95, 105 } };

extern int g_serveractive;

// "SLV_IDLE" is a group of sentences, "!SLV_IDLE0" a single sentence, everything else a file
static bool IsSentenceGroup( const std::string &wave )
{
	return wave[0] != '!' && wave.find_first_of( "/." ) == std::string::npos;
}

static std::string RangeToText( const sound_range_t &range )
{
	return range.min == range.max ? va( "%g", range.min ) : va( "%g-%g", range.min, range.max );
}

static void Cmd_DumpSoundScripts_f( void )
{
	const char *filter = CMD_ARGC() > 1 ? CMD_ARGV( 1 ) : "";
	int count = 0;

	g_soundScripts.ForEach( [&]( const std::string &name, const sound_script_t &script, bool fromFile, bool used )
	{
		if( Q_strnicmp( name.c_str(), filter, Q_strlen( filter )))
			return;
		count++;

		// the values are complete only after an entity has used the script
		if( !used )
		{
			ALERT( at_console, "%s: in the file, not used by this map\n", name.c_str( ));
			return;
		}
		ALERT( at_console, "%s:%s channel %s, volume %s, attenuation %g, pitch %s\n", name.c_str(), fromFile ? " (file)" : "",
			CSoundScripts::ChannelName( script.channel ), RangeToText( script.volume ).c_str(), script.attenuation, RangeToText( script.pitch ).c_str( ));
		for( const std::string &wave : script.waves )
			ALERT( at_console, "    %s\n", wave.c_str( ));
	});
	ALERT( at_console, "dump_soundscripts: %d scripts, %d errors in the file\n", count, (int)g_soundScriptErrors.Messages().size( ));
}

void SoundScripts_Init( void )
{
	g_engfuncs.pfnAddServerCommand( "dump_soundscripts", Cmd_DumpSoundScripts_f );
}

void SoundScripts_Load( void )
{
	g_soundScripts.Clear();
	g_soundScriptErrors.Clear();

	std::vector<uint8_t> data;
	if( !fs::FileExists( SOUND_SCRIPTS_FILE ) || !fs::LoadFileToBuffer( SOUND_SCRIPTS_FILE, data ))
		return;

	const std::string_view text( reinterpret_cast<const char *>( data.data( )), data.size( ));
	g_soundScripts.Read( text, SOUND_SCRIPTS_FILE, g_soundScriptErrors );
	for( const std::string &message : g_soundScriptErrors.Messages( ))
		ALERT( at_error, "%s\n", message.c_str( ));
}

bool SoundScripts_Read( std::string_view text, std::string_view fileName, config::ErrorList &errors )
{
	return g_soundScripts.Read( text, fileName, errors );
}

const config::ErrorList &SoundScripts_Errors( void )
{
	return g_soundScriptErrors;
}

static void PrecacheWaves( const sound_script_t *script )
{
	for( const std::string &wave : script->waves )
	{
		if( wave[0] != '!' && !IsSentenceGroup( wave ))
			UTIL_PrecacheSound( wave.c_str( ));
	}
}

// needed on every map, because code that belongs to no entity or to any entity plays them
static const sound_script_default_t g_commonSounds[] =
{
	{ "Item.Materialize", CHAN_WEAPON, { "items/suitchargeok1.wav" }, 150 },
	{ "Ammo.Pickup", CHAN_ITEM, { "items/9mmclip1.wav" } },
	{ "Weapon.Drop", CHAN_VOICE, { "items/weapondrop1.wav" }, { 95, 124 } },
	{ "Player.Pain", CHAN_VOICE, { "player/pl_pain5.wav", "player/pl_pain6.wav", "player/pl_pain7.wav" } },
	{ "Player.Death", CHAN_VOICE, { "player/pl_pain5.wav", "player/pl_pain6.wav", "player/pl_pain7.wav" } },
	{ "Player.FallBodySplat", CHAN_ITEM, { "common/bodysplat.wav" } },
	{ "Player.UnderwaterExhale", CHAN_BODY, { "player/pl_swim1.wav", "player/pl_swim2.wav", "player/pl_swim3.wav", "player/pl_swim4.wav" }, PITCH_NORM, 0.8f },
	{ "Player.Undrown", CHAN_VOICE, { "player/pl_wade1.wav" } },
	{ "Player.EmergeInhale", CHAN_VOICE, { "player/pl_wade2.wav" } },
	{ "Player.Wade", CHAN_BODY, { "player/pl_wade1.wav", "player/pl_wade2.wav", "player/pl_wade3.wav", "player/pl_wade4.wav" } },
	{ "Player.AdrenalineUse", CHAN_STATIC, { "items/smallmedkit1.wav" } },
	{ "Player.AntiradUse", CHAN_STATIC, { "items/smallmedkit1.wav" } },
	{ "Player.TrainUse", CHAN_ITEM, { "plats/train_use1.wav" }, PITCH_NORM, 0.8f },
	{ "Player.Use", CHAN_ITEM, { "common/wpn_select.wav" }, PITCH_NORM, 0.4f },
	{ "Player.UseDeny", CHAN_ITEM, { "common/wpn_denyselect.wav" }, PITCH_NORM, 0.4f },
	{ "Player.FlashlightOn", CHAN_WEAPON, { "items/flashlight1.wav" } },
	{ "Player.FlashlightOff", CHAN_WEAPON, { "items/flashlight1.wav" } },
	{ "Player.NVGOn", CHAN_WEAPON, { "items/flashlight1.wav" } },
	{ "Player.NVGOff", CHAN_WEAPON, { "items/flashlight1.wav" } },
	{ "SprayCan.Paint", CHAN_VOICE, { "player/sprayer.wav" } },
	{ "Object.EnterWater", CHAN_BODY, { "player/pl_wade1.wav" } },
	{ "Object.LeaveWater", CHAN_BODY, { "player/pl_wade2.wav" } },
	{ "BaseGrenade.Debris", CHAN_VOICE, { "weapons/debris1.wav", "weapons/debris2.wav", "weapons/debris3.wav" }, PITCH_NORM, 0.55f },
	{ "Grenade.Bounce", CHAN_VOICE, { "weapons/grenade_hit1.wav", "weapons/grenade_hit2.wav", "weapons/grenade_hit3.wav" }, PITCH_NORM, 0.25f },
	{ "DoSpark", CHAN_VOICE, { "buttons/spark1.wav", "buttons/spark2.wav", "buttons/spark3.wav", "buttons/spark4.wav", "buttons/spark5.wav", "buttons/spark6.wav" }, PITCH_NORM, { 0.1f, 0.3f }, ATTN_STATIC },
	{ "Material.Spark", CHAN_STATIC, { "buttons/spark5.wav", "buttons/spark6.wav" }, PITCH_NORM, { 0.7f, 1.0f } },
	{ "NPC.Gibbed", CHAN_WEAPON, { "common/bodysplat.wav" } },
	{ "NPC.BodyDrop_Heavy", CHAN_BODY, { "common/bodydrop3.wav", "common/bodydrop4.wav" }, 90 },
	{ "NPC.BodyDrop_Light", CHAN_BODY, { "common/bodydrop3.wav", "common/bodydrop4.wav" } },
	{ "NPC.SwishSound", CHAN_BODY, { "zombie/claw_miss2.wav" } },
};

void SoundScripts_PrecacheCommon( void )
{
	for( const sound_script_default_t &sound : g_commonSounds )
		CBaseEntity::PrecacheSoundScript( sound );
	CBaseEntity::PrecacheSoundScript( "Weapon.Pickup", SOUND_ITEM_PICKUP );
	for( const sound_script_default_t &sound : g_commonSounds )
	{
		if( FStrEq( sound.name, "Grenade.Bounce" ))
			CBaseEntity::PrecacheSoundScript( "HandGrenade.Bounce", sound );
	}
}

static void PrecacheScript( const char *name, const sound_script_t *script )
{
	// the usual one too, others of the same class may use it
	PrecacheWaves( script );
	if( const std::string *own = EntityTemplates_SoundScript( EntityTemplates_Current(), name ))
		PrecacheWaves( g_soundScripts.DefineCopy( *own, *script ));
}

void CBaseEntity::PrecacheSoundScript( const sound_script_default_t &standard )
{
	PrecacheScript( standard.name, g_soundScripts.Define( standard ));
}

void CBaseEntity::PrecacheSoundScript( const char *name, const sound_script_default_t &base )
{
	PrecacheScript( name, g_soundScripts.Define( name, base ));
}

struct chosen_sound_t
{
	const sound_script_t	*script;
	int	index;
	float	volume;
	int	pitch;
};

// what the template of the entity uses instead
static const sound_script_t *FindScript( const CBaseEntity *entity, const char *name )
{
	if( const std::string *own = EntityTemplates_SoundScript( entity, name ))
	{
		if( const sound_script_t *script = g_soundScripts.Find( *own ))
			return script;
	}
	return g_soundScripts.Find( name );
}

static bool ChooseSound( const char *name, const sound_modifier_t &modifier, const CBaseEntity *entity, chosen_sound_t &sound )
{
	sound.script = FindScript( entity, name );
	if( !sound.script )
	{
		ALERT( at_warning, "%s: sound script \"%s\" was not precached\n", STRING( entity->pev->classname ), name );
		return false;
	}

	const sound_script_t &script = *sound.script;
	if( script.waves.empty() && !modifier.wave )
		return false;	// silenced by the file

	const int count = modifier.wave ? 1 : (int)script.waves.size();
	sound.index = modifier.flags ? 0 : RANDOM_LONG( 0, count - 1 );
	if( sound.index == modifier.avoidWave && count > 1 )
		sound.index = ( sound.index + RANDOM_LONG( 1, count - 1 )) % count;

	const float basePitch = (float)RANDOM_LONG( Q_rint( script.pitch.min ), Q_rint( script.pitch.max ));
	sound.volume = bound( 0.0f, RANDOM_FLOAT( script.volume.min, script.volume.max ) * modifier.volumeScale, 1.0f );
	sound.pitch = bound( 1, Q_rint( basePitch * modifier.pitchScale + modifier.pitchShift ), 255 );
	return true;
}

int CBaseEntity::EmitSoundScript( const char *name, const sound_modifier_t &modifier )
{
	chosen_sound_t sound;
	if( !ChooseSound( name, modifier, this, sound ))
		return -1;

	const std::string wave = modifier.wave ? modifier.wave : sound.script->waves[sound.index];
	if( IsSentenceGroup( wave ))
		SENTENCEG_PlayRndSz( edict(), wave.c_str(), sound.volume, sound.script->attenuation, modifier.flags, sound.pitch );
	else
		EMIT_SOUND_DYN( edict(), sound.script->channel, wave.c_str(), sound.volume, sound.script->attenuation, modifier.flags, sound.pitch );
	return sound.index;
}

int CBaseEntity::EmitAmbientSoundScript( const Vector &origin, const char *name, const sound_modifier_t &modifier )
{
	chosen_sound_t sound;
	if( !ChooseSound( name, modifier, this, sound ))
		return -1;

	const std::string wave = modifier.wave ? modifier.wave : sound.script->waves[sound.index];
	if( IsSentenceGroup( wave ))
		SENTENCEG_PlayRndSz( edict(), wave.c_str(), sound.volume, sound.script->attenuation, modifier.flags, sound.pitch );
	else
		UTIL_EmitAmbientSound( edict(), origin, wave.c_str(), sound.volume, sound.script->attenuation, modifier.flags, sound.pitch );
	return sound.index;
}

void CBaseEntity::StopSoundScript( const char *name, const char *customWave )
{
	if( !g_serveractive )
		return;	// the map ends, the strings of the entities are gone already

	if( const sound_script_t *script = FindScript( this, name ))
	{
		if( customWave )
		{
			STOP_SOUND( edict(), script->channel, customWave );
			return;
		}
		for( const std::string &wave : script->waves )
		{
			if( !IsSentenceGroup( wave ))
				STOP_SOUND( edict(), script->channel, wave.c_str( ));
		}
	}
}
