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
#ifndef PLAYER_H
#define PLAYER_H


#include "pm_materials.h"
#include "inventory_set.h"
#include "player_abilities.h"


#define PLAYER_FATAL_FALL_SPEED	1024	// approx 60 feet
#define PLAYER_MAX_SAFE_FALL_SPEED	580	// approx 20 feet
#define DAMAGE_FOR_FALL_SPEED		(float)100 / ( PLAYER_FATAL_FALL_SPEED - PLAYER_MAX_SAFE_FALL_SPEED )// damage per unit per second.
#define PLAYER_MIN_BOUNCE_SPEED	200
#define PLAYER_FALL_PUNCH_THRESHHOLD	(float)350 // won't punch player's screen/make scrape noise unless player falling at least this fast.

//
// Player PHYSICS FLAGS bits
//
#define		PFLAG_ONLADDER		( 1<<0 )
#define		PFLAG_ONSWING		( 1<<0 )
#define		PFLAG_ONTRAIN		( 1<<1 )
#define		PFLAG_ONBARNACLE	( 1<<2 )
#define		PFLAG_DUCKING		( 1<<3 )		// In the process of ducking, but totally squatted yet
#define		PFLAG_USING			( 1<<4 )		// Using a continuous entity
#define		PFLAG_OBSERVER		( 1<<5 )		// player is locked in stationary cam mode. Spectators can move, observers can't.
#define		PFLAG_ONROPE		( 1<<6 )

//
// generic player
//
//-----------------------------------------------------
//This is Half-Life player entity
//-----------------------------------------------------
#define CSUITPLAYLIST		4		// max of 4 suit sentences queued up at any time

#define SUIT_GROUP			TRUE
#define SUIT_SENTENCE		FALSE

#define SUIT_REPEAT_OK		0
#define SUIT_NEXT_IN_30SEC		30
#define SUIT_NEXT_IN_1MIN		60
#define SUIT_NEXT_IN_5MIN		300
#define SUIT_NEXT_IN_10MIN		600
#define SUIT_NEXT_IN_30MIN		1800
#define SUIT_NEXT_IN_1HOUR		3600

#define CSUITNOREPEAT		32

#define SOUND_FLASHLIGHT_ON		"items/flashlight1.wav"
#define SOUND_FLASHLIGHT_OFF		"items/flashlight1.wav"

#define TEAM_NAME_LENGTH	16

typedef enum
{
	PLAYER_IDLE,
	PLAYER_WALK,
	PLAYER_JUMP,
	PLAYER_SUPERJUMP,
	PLAYER_DIE,
	PLAYER_ATTACK1,
} PLAYER_ANIM;

#define MAX_ID_RANGE 2048
#define SBAR_STRING_SIZE 128

enum sbar_data
{
	SBAR_ID_TARGETNAME = 1,
	SBAR_ID_TARGETHEALTH,
	SBAR_ID_TARGETARMOR,
	SBAR_END,
};

class CRope;

#define CHAT_INTERVAL 1.0f

#define MAX_KEYCATCHERS	MAX_ENTITYARRAY

typedef struct
{
	const char	*buttonName;
	int		buttonCode;
} catchtable_t;

class CPlayerKeyCatcher : public CBaseDelay
{
	DECLARE_CLASS( CPlayerKeyCatcher, CBaseDelay );
public:
	string_t	m_iszKeyPressed;
	string_t	m_iszKeyReleased;
	string_t	m_iszKeyHoldDown;

	DECLARE_DATADESC();	

	void	Spawn( void );
	void	KeyValue( KeyValueData *pkvd );
	void	CatchButton( CBaseEntity *pActivator, int buttons, int pressed, int released );
	int	ObjectCaps( void ) { return BaseClass::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }

	virtual int Restore( CRestore &restore );
};

// result of giving or setting an inventory item, below INVENTORY_ITEM_GIVEN nothing was given
enum
{
	INVENTORY_ITEM_NONE_GIVEN_MAXITEMS = -2,	// too many different items
	INVENTORY_ITEM_NONE_GIVEN_MAXCOUNT = -1,
	INVENTORY_ITEM_NO_CHANGE = 0,
	INVENTORY_ITEM_GIVEN = 1,
	INVENTORY_ITEM_GIVEN_OVERFLOW,	// more than fits
	INVENTORY_ITEM_COUNT_CHANGED,
};

#include "object_hints.h"

#define PLAYER_SEARCH_RADIUS	64.0f	// of the use key
#define MAX_JOURNAL_SECTIONS	8
#define MAX_MESSAGE_BOXES	8
#define SPECIAL_ITEMS		3	// antidotes, syringes against radiation, adrenaline

class CBasePlayer : public CBaseMonster
{
	DECLARE_CLASS( CBasePlayer, CBaseMonster );
public:
	int		random_seed;    // See that is shared between client & server for shared weapons code

	int		m_iPlayerSound;// the index of the sound list slot reserved for this player
	int		m_iTargetVolume;// ideal sound volume. 
	int		m_iWeaponVolume;// how loud the player's weapon is right now.
	int		m_iExtraSoundTypes;// additional classification for this weapon's sound
	int		m_iWeaponFlash;// brightness of the weapon flash
	float		m_flStopExtraSoundTime;
	
	float		m_flFlashLightTime;	// Time until next battery draw/Recharge
	int		m_iFlashBattery;		// Flashlight Battery Draw

	int		m_afButtonLast;
	int		m_afButtonPressed;
	int		m_afButtonReleased;
	
	edict_t		*m_pentSndLast;			// last sound entity to modify player room type
	float		m_flSndRange;			// dist from player to sound entity
	float		m_flSndRoomtype;
	float		m_flFallVelocity;

	// player_inventory.cpp and player_abilities.cpp
	string_t		m_iszInventoryItems[MAX_INVENTORY_ITEMS];
	int		m_iInventoryCounts[MAX_INVENTORY_ITEMS];
	int		InventoryIndex( const char *name ) const;	// -1: the player doesn't have it
	int		InventoryCount( const char *name ) const;
	bool		CanHaveInventoryItem( const char *name ) const;
	int		GiveInventoryItem( string_t name, int count, bool allowOverflow = false );	// INVENTORY_ITEM_*
	int		SetInventoryItem( string_t name, int count, bool allowOverflow = false );
	bool		RemoveInventoryItem( const char *name, int count );
	void		RemoveInventory( void );

	int		m_iRadcans, m_iAdrenalines;	// antidotes are in m_rgItems
	float		m_flAntidoteEnd, m_flRadcanEnd;	// protection by the last one that was used
	float		m_flAdrenalineEnd;
	int		m_iAdrenalineSaves;		// deaths that it still prevents
	float		m_flNextRevive;		// 0: no revival, not saved because nobody can save while dead
	int		m_bitsLastDamage;
	bool		CanRevive( void ) const;
	void		Revive( void );

	int		m_iSuppressed;		// PLAYER_SUPPRESS_*
	bool		IsSuppressed( int ability ) const { return FBitSet( m_iSuppressed, ability ); }
	void		SetSuppressed( int abilities );
	void		SetSuppressedByWeapon( int abilities );	// in addition, while the weapon is held
	int		m_iSuppressedByWeapon;
	float		m_flSpeedOverride;		// 0: usual speed
	bool		m_bSpeedAbsolute;		// otherwise a factor
	float		GetBaseSpeed( void ) const;
	float		GetOverriddenSpeed( void ) const;

	float		m_flMaxArmor;		// 0: that of the game features
	float		m_flArmorStrength;		// health points that a point of armor protects, 0: usual
	virtual float	MaxArmor( void ) const;
	float		ArmorStrength( void ) const;
	void		SetMaxArmor( float maxArmor, bool clampArmor );
	void		SetMaxHealth( float maxHealth, bool clampHealth );
	void		ReportArmor( void );	// the suit tells the new level

	bool		m_bOwnFlashlight;		// works without the suit
	bool		m_bSuitLightRemoved;	// the suit has no flashlight
	bool		m_bNightVision;
	bool		m_bNightVisionOn;	// the light that is on is the night vision
	void		SendNightVision( void );
	bool		HasFlashlight( void ) const;
	void		RemoveSuitLight( void );
	bool		m_bFlashlightOn;
	bool		m_bFlashlightFlicker;
	float		m_flNextFlicker;
	void		UpdateFlicker( void );
	void		SetLongJump( bool enable );

	bool		m_bHidePickups;		// only while a player_stash gives things back
	void		NotifyPickup( const char *className );
	void		NotifyWeaponPickup( int id );
	BOOL		m_fSafeFall;	// the next landing does no damage

	EHANDLE		m_hCamera;		// active trigger_camera
	bool		m_bCameraProtects;	// no damage as long as it is active
	bool		m_bCameraEndsByUse;	// the use key ends it
	
	int		m_rgItems[MAX_ITEMS];
	int		m_fKnownItem;		// True when a new item needs to be added
	int		m_fNewAmmo;			// True when a new item has been added

	unsigned int	m_afPhysicsFlags;	// physics flags - set when 'normal' physics should be revisited or overriden
	float		m_fNextSuicideTime; // the time after which the player can next use the suicide command


// these are time-sensitive things that we keep track of
	float		m_flTimeStepSound;	// when the last stepping sound was made
	float		m_flTimeWeaponIdle; // when to play another weapon idle animation.
	float		m_flSwimTime;		// how long player has been underwater
	float		m_flDuckTime;		// how long we've been ducking
	float		m_flWallJumpTime;	// how long until next walljump

	float		m_flSuitUpdate;					// when to play next suit update
	int		m_rgSuitPlayList[CSUITPLAYLIST];// next sentencenum to play for suit update
	int		m_iSuitPlayNext;				// next sentence slot for queue storage;
	int		m_rgiSuitNoRepeat[CSUITNOREPEAT];		// suit sentence no repeat list
	float		m_rgflSuitNoRepeatTime[CSUITNOREPEAT];	// how long to wait before allowing repeat
	int		m_lastDamageAmount;		// Last damage taken
	float		m_tbdPrev;				// Time-based damage timer

	float		m_flgeigerRange;		// range to nearest radiation source
	float		m_flgeigerDelay;		// delay per update of range msg to client
	int		m_igeigerRangePrev;
	int		m_iStepLeft;			// alternate left/right foot stepping sound
	char		m_szTextureName[CBTEXTURENAMEMAX];	// current texture name we're standing on
	char		m_chTextureType;		// current texture type

	int		m_idrowndmg;			// track drowning damage taken
	int		m_idrownrestored;		// track drowning damage restored

	int		m_bitsHUDDamage;		// Damage bits for the current fame. These get sent to 
												// the hude via the DAMAGE message
	BOOL		m_fInitHUD;				// True when deferred HUD restart msg needs to be sent
	BOOL		m_fGameHUDInitialized;
	int		m_iTrain;				// Train control position
	BOOL		m_fWeapon;				// Set this to FALSE to force a reset of the current weapon HUD info

	EHANDLE		m_pTank;				// the tank which the player is currently controlling,  NULL if no tank
	EHANDLE		m_pMonitor;
	EHANDLE		m_pHoldableItem;
	EHANDLE		m_pVehicle;
	EHANDLE		m_hDrivenVehicle;	// func_vehicle
	float		m_fDeadTime;			// the time at which the player died  (used in PlayerDeathThink())

	BOOL		m_fNoPlayerSound;	// a debugging feature. Player makes no sound if this is true. 
	BOOL		m_fLongJump; // does this player have the longjump module?
	int		m_iInCarState;		// player in car

	float		m_tSneaking;
	int		m_iUpdateTime;		// stores the number of frame ticks before sending HUD update messages
	int		m_iClientHealth;	// the health currently known by the client.  If this changes, send a new
	int		m_iClientBattery;	// the Battery currently known by the client.  If this changes, send a new
	int		m_iHideHUD;		// the players hud weapon info is to be hidden
	int		m_iClientHideHUD;
	int		m_iFOV;			// field of view
	int		m_iClientFOV;	// client's known FOV
	byte		m_iClientWeapons[MAX_WEAPON_BYTES];	// client's known weapon flags
	int		m_iClientSndRoomtype;	// client last roomtype set by sound entity

	// usable player items 
	CBasePlayerItem	*m_rgpPlayerItems[MAX_ITEM_TYPES];
	CBasePlayerItem	*m_pActiveItem;
	CBasePlayerItem	*m_pClientActiveItem;  // client version of the active item
	CBasePlayerItem	*m_pLastItem;

	// don't save restore this
	EHANDLE		m_hKeyCatchers[MAX_KEYCATCHERS];
	int		m_iNumKeyCatchers;

	// shared ammo slots
	int		m_rgAmmo[MAX_AMMO_SLOTS];
	int		m_rgAmmoLast[MAX_AMMO_SLOTS];
	int		m_iMaxAmmo[MAX_AMMO_SLOTS];	// changed by the map, 0: the usual amount, -1: none at all
	bool		m_bSendWeaponLimits;

	Vector		m_vecAutoAim;
	BOOL		m_fOnTarget;
	int		m_iDeaths;
	float		m_flRespawnTimer;	// used in PlayerDeathThink() to make sure players can always respawn

	int		m_lastx, m_lasty;  // These are the previous update's crosshair angles, DON"T SAVE/RESTORE

	int		m_nCustomSprayFrames;// Custom clan logo frames for this player
	float		m_flNextDecalTime;// next time this player can spray a decal

	char		m_szTeamName[TEAM_NAME_LENGTH];

	virtual void Spawn( void );
	void Pain( void );

//	virtual void Think( void );
	virtual void Jump( void );
	virtual void Duck( void );
	virtual void PreThink( void );
	virtual void PostThink( void );
	virtual Vector GetGunPosition( void );
	virtual int TakeHealth( float flHealth, int bitsDamageType );
	virtual void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType);
	virtual int TakeDamage( entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType);
	virtual void	Killed( entvars_t *pevAttacker, int iGib );
	virtual Vector BodyTarget( const Vector &posSrc ) { return Center( ) + pev->view_ofs * RANDOM_FLOAT( 0.5, 1.1 ); };		// position to shoot at
	virtual void StartSneaking( void ) { m_tSneaking = gpGlobals->time - 1; }
	virtual void StopSneaking( void ) { m_tSneaking = gpGlobals->time + 30; }
	virtual BOOL IsSneaking( void ) { return m_tSneaking <= gpGlobals->time; }
	virtual BOOL IsAlive( void ) { return (pev->deadflag == DEAD_NO) && pev->health > 0; }
	virtual BOOL ShouldFadeOnDeath( void ) { return FALSE; }
	virtual BOOL IsPlayer( void ) { return TRUE; }		// Spectators should return FALSE for this, they aren't "players" as far as game logic is concerned

	virtual BOOL IsNetClient( void ) { return TRUE; }		// Bots should return FALSE for this, they can't receive NET messages
															// Spectators should return TRUE for this
	virtual const char *TeamID( void );

	virtual int Restore( CRestore &restore );

	void RenewItems(void);
	void PackDeadPlayerItems( void );
	void RemoveAllItems( BOOL removeSuit, BOOL removeCycler = TRUE );
	BOOL SwitchWeapon( CBasePlayerItem *pWeapon );

	// JOHN:  sends custom messages if player HUD data has changed  (eg health, ammo)
	virtual void UpdateClientData( void );
	
	DECLARE_DATADESC();

	// Player is moved across the transition by other means
	virtual int	ObjectCaps( void ) { return CBaseMonster :: ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	virtual void	Precache( void );
	BOOL		IsOnLadder( void );
	BOOL		FlashlightIsOn( void );
	void		FlashlightTurnOn( void );
	void		FlashlightTurnOff( void );
	
	void UpdatePlayerSound ( void );
	void UpdatePlayerTimers();
	void UpdateWeaponTimers();
	void DeathSound ( void );

	void TransferReset( void );
	void UpdateKeyCatchers( void );

	int Classify ( void );
	void SetAnimation( PLAYER_ANIM playerAnim );
	void SetWeaponAnimType( const char *szExtention );
	char m_szAnimExtention[32];

	// custom player functions
	virtual void ImpulseCommands( void );
	void CheatImpulseCommands( int iImpulse );

	void StartDeathCam( void );
	void StartObserver( Vector vecPosition, Vector vecViewAngle );

	void AddPoints( int score, BOOL bAllowNegativeScore );
	void AddPointsToTeam( int score, BOOL bAllowNegativeScore );
	BOOL AddPlayerItem( CBasePlayerItem *pItem );
	BOOL RemovePlayerItem( CBasePlayerItem *pItem );
	void DropPlayerItem ( char *pszItemName );
	BOOL HasPlayerItem( CBasePlayerItem *pCheckItem );
	CBasePlayerItem *GetNamedPlayerItem( const char *name ) const;
	BOOL HasNamedPlayerItem( const char *pszItemName );
	BOOL HasWeapons( void );// do I have ANY weapons?
	void SelectPrevItem( int iItem );
	void SelectNextItem( int iItem );
	void SelectLastItem(void);
	void SelectItem(const char *pstr);
	void ItemPreFrame( void );
	void ItemPostFrame( void );
	void GiveNamedItem( const char *szName );
	void EnableControl(BOOL fControl);
	void HideWeapons( BOOL fHideWeapons );
	void SnapEyeAngles( const Vector &viewAngles );

	int  GetMaxAmmo( int index ) const;
	void SendWeaponLimits( void );

	CBaseEntity *FindUseEntity( void );	// what the use key would reach
	float		m_flNextHintUpdate;	// object_hints.cpp
	std::vector<shown_hint_t> m_shownHints;

	// notes on the screen (player_notes.cpp)
	void ResendNotes( void );
	void SendInventory( void );
	void AddJournalRecord( string_t section, string_t record, bool notify );	// one for each section, an empty one removes it
	void ShowMessageBox( CBaseEntity *pMessageBox, const Vector &origin, float distance );	// closes farther away, 0: never
	void CloseMessageBox( int entityIndex );
	void CheckMessageBoxes( void );
	string_t	m_iszJournalSections[MAX_JOURNAL_SECTIONS];
	string_t	m_iszJournalRecords[MAX_JOURNAL_SECTIONS];
	EHANDLE		m_hMessageBoxes[MAX_MESSAGE_BOXES];
	Vector		m_vecMessageBoxOrigins[MAX_MESSAGE_BOXES];
	float		m_flMessageBoxDistances[MAX_MESSAGE_BOXES];
	string_t	m_iszClientItems[MAX_INVENTORY_ITEMS + SPECIAL_ITEMS];	// what the client knows
	int		m_iClientItemCounts[MAX_INVENTORY_ITEMS + SPECIAL_ITEMS];
	bool		m_bSilentInventory;	// the next changes are not shown as picked up

	int  GiveAmmo( int iAmount, char *szName, int iMax );
	void SendAmmoUpdate(void);

	void WaterMove( void );
	void PlayerDeathThink( void );
	void PlayerUse( void );

	void CheckSuitUpdate();
	void SetSuitUpdate(char *name, int fgroup, int iNoRepeat);
	void UpdateGeigerCounter( void );
	void CheckTimeBasedDamage( void );

	BOOL FBecomeProne ( void );
	void BarnacleVictimBitten ( entvars_t *pevBarnacle );
	void BarnacleVictimReleased ( void );
	static int GetAmmoIndex(const char *psz);
	int AmmoInventory( int iAmmoIndex );
	int Illumination( void );

	void ResetAutoaim( void );
	Vector AutoaimDeflection( Vector &vecSrc, float flDist, float flDelta  );

	void ForceClientDllUpdate( void );  // Forces all client .dll specific data to be resent to client.

	void DeathMessage( entvars_t *pevKiller );
          void SendStartMessages( void );
 
	void SetCustomDecalFrames( int nFrames );
	int GetCustomDecalFrames( void );

	void LetGoRope( void );
	// greatest damage that takes no more than this health, because armor takes a part
	float GetDamageForHealth( float health, int bitsDamageType ) const;

	bool IsOnRope() const { return ( m_afPhysicsFlags & PFLAG_ONROPE ) != 0; }

	void SetOnRopeState( bool bOnRope )
	{
		if( bOnRope )
			m_afPhysicsFlags |= PFLAG_ONROPE;
		else
			m_afPhysicsFlags &= ~PFLAG_ONROPE;
	}

	CRope* GetRope();	// NULL when the rope was removed
	void SetRope( CRope* pRope );

	void SetIsClimbing( const bool bIsClimbing )
	{
		m_bIsClimbing = bIsClimbing;
	}

	void CheckCompatibility( void );
	bool CanEnterVehicle( CBaseEntity *pVehicle );
	bool EnterVehicle( CBaseEntity *pVehicle );
	void LeaveVehicle( const Vector &vecExitPoint, const Vector &vecExitAngles );

	void UpdateHoldableItem( void );
	void PickHoldableItem( CBaseEntity *pObject );
	void DropHoldableItem( void );

	//Player ID
	void InitStatusBar( void );
	void UpdateStatusBar( void );
	int m_izSBarState[ SBAR_END ];
	float m_flNextSBarUpdateTime;
	// what monster_info.cpp has sent, not saved: the HUD starts empty
	EHANDLE m_hInfoTarget;
	float m_flInfoTime;
	int m_iInfoHealth;
	float m_flStatusBarDisappearDelay;
	char m_SbarString0[ SBAR_STRING_SIZE ];
	char m_SbarString1[ SBAR_STRING_SIZE ];
	
	float m_flNextChatTime;
	int m_iStartMessage;	
	int	m_iSndRoomtype;	// last roomtype set by sound entity

	// the displacer took the player to Xen
	BOOL	m_fInXen;
	Vector	m_vecDisplacerReturn;
	int	m_iDisplacerRoomtype;
	void	LeaveXen( void );
 
	float	m_flHoldableItemDistance;
	Vector	m_vecHoldableItemPosition;
	Vector4D m_quatHoldableRelative; // camera-to-object relative rotation at pickup
	EHANDLE	m_hRope;

	float	m_flLastClimbTime;
	bool	m_bIsClimbing;

	// rain variables
	int	m_iRainDripsPerSecond;
	float	m_flRainWindX;
	float	m_flRainWindY;
	float	m_flRainRandX;
	float	m_flRainRandY;

	int	m_iRainIdealDripsPerSecond;
	float	m_flRainIdealWindX;
	float	m_flRainIdealWindY;
	float	m_flRainIdealRandX;
	float	m_flRainIdealRandY;

	float	m_flRainEndFade;		// 0 means off
	float	m_flRainNextFadeUpdate;

	bool	m_bRainNeedsUpdate;		// don't save\restore this
};


// The player that has fired an entity. Without one it is the only player of a single player game, otherwise NULL.
CBasePlayer *UTIL_TargetPlayer( CBaseEntity *pActivator, bool mustBeAlive = true );

extern BOOL gInitHUD;

#endif // PLAYER_H

