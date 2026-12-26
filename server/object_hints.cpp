/*
object_hints.cpp - marks the entities that the player can use

The client keeps a hint until it is changed or removed, so only changes are sent.
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "user_messages.h"
#include "object_hints.h"
#include "object_hint_set.h"
#include "filesystem_utils.h"
#include <algorithm>

static constexpr float UPDATE_INTERVAL = 0.1f;
static constexpr size_t MAX_HINTS = 32;
static const char *FILE_NAME = "templates/objecthint.json";

static CObjectHintSet g_hintSet;

void ObjectHints_Load( void )
{
	g_hintSet.Clear();

	std::vector<uint8_t> data;
	if( !fs::FileExists( FILE_NAME ) || !fs::LoadFileToBuffer( FILE_NAME, data ))
		return;

	config::ErrorList errors;
	g_hintSet.Read( std::string_view( reinterpret_cast<const char *>( data.data( )), data.size( )), FILE_NAME, errors );
	for( const std::string &message : errors.Messages( ))
		ALERT( at_error, "%s\n", message.c_str( ));
}

static const object_hint_t *HintFor( CBaseEntity *pEntity )
{
	const object_hint_t *hint = nullptr;
	if( !FStringNull( pEntity->m_iszObjectHint ))
		hint = g_hintSet.Find( STRING( pEntity->m_iszObjectHint ));
	if( !hint && FClassnameIs( pEntity->pev, "item_pickup" ) && !FStringNull( pEntity->pev->netname ))
		hint = g_hintSet.ForItem( STRING( pEntity->pev->netname ));
	if( !hint )
		hint = g_hintSet.ForClass( pEntity->GetClassname( ));
	if( !hint && dynamic_cast<CBasePlayerAmmo *>( pEntity ))
		hint = g_hintSet.ForCategory( "ammo" );
	if( !hint && dynamic_cast<CBasePlayerItem *>( pEntity ))
		hint = g_hintSet.ForCategory( "weapon" );
	return hint;
}

static const hint_visual_t *ChooseVisual( const hint_visuals_t &visuals, CBaseEntity *pEntity, CBasePlayer *pPlayer )
{
	const hint_visual_t *visual = &visuals.normal;
	if( !( visuals.unusable == visuals.normal ) && !pEntity->IsUsefulFor( pPlayer ))
		visual = &visuals.unusable;
	else if( !( visuals.locked == visuals.normal ) && pEntity->IsLockedByMaster( ))
		visual = &visuals.locked;
	return visual->sprite.empty() ? nullptr : visual;
}

// the center, for brushes of the side that the player sees
static Vector HintPosition( CBaseEntity *pEntity, CBasePlayer *pPlayer )
{
	const Vector center = pEntity->Center();
	if( !pEntity->IsBSPModel( ))
		return center;

	TraceResult tr;
	UTIL_TraceLine( pPlayer->EyePosition(), center, ignore_monsters, pPlayer->edict(), &tr );
	if( tr.pHit != pEntity->edict( ))
		return center;
	Vector axes[3];
	UTIL_MakeVectorsPrivate( pEntity->GetAbsAngles(), axes[0], axes[1], axes[2] );
	const Vector delta = tr.vecEndPos - center;
	const Vector *best = std::max_element( std::begin( axes ), std::end( axes ), [&]( const Vector &a, const Vector &b )
	{
		return fabs( DotProduct( delta, a )) < fabs( DotProduct( delta, b ));
	});
	return center + *best * DotProduct( delta, *best );
}

static bool IsVisible( CBaseEntity *pEntity, CBasePlayer *pPlayer )
{
	const Vector eyes = pPlayer->EyePosition(), center = pEntity->Center();
	TraceResult tr;
	UTIL_TraceLine( eyes, center, dont_ignore_monsters, pPlayer->edict(), &tr );
	if( tr.flFraction == 1.0f || tr.pHit == pEntity->edict( ))
		return true;

	// through a single glass brush
	const CBaseEntity *pHit = CBaseEntity::Instance( tr.pHit );
	if( !pHit || pHit->pev->rendermode == kRenderNormal || pHit->pev->renderamt <= 0.0f || !const_cast<CBaseEntity *>( pHit )->IsBSPModel( ))
		return false;
	TraceResult back;
	UTIL_TraceLine( center, eyes, dont_ignore_monsters, pEntity->edict(), &back );
	return back.pHit == tr.pHit;
}

static void SendHint( CBasePlayer *pPlayer, const shown_hint_t &hint )
{
	MESSAGE_BEGIN( MSG_ONE, gmsgObjectHint, NULL, pPlayer->pev );
		WRITE_BYTE( 1 );
		WRITE_SHORT( hint.entity );
		for( int color : hint.visual->color )
			WRITE_BYTE( color );
		WRITE_COORD( hint.size );
		WRITE_COORD( hint.offset.x );
		WRITE_COORD( hint.offset.y );
		WRITE_COORD( hint.offset.z );
		WRITE_STRING( hint.visual->sprite.c_str( ));
	MESSAGE_END();
}

static void SendRemoval( CBasePlayer *pPlayer, int entity )
{
	MESSAGE_BEGIN( MSG_ONE, gmsgObjectHint, NULL, pPlayer->pev );
		WRITE_BYTE( 0 );
		WRITE_SHORT( entity );
	MESSAGE_END();
}

void ObjectHints_Update( CBasePlayer *pPlayer )
{
	if( g_hintSet.Empty() || pPlayer->m_flNextHintUpdate > gpGlobals->time )
		return;
	pPlayer->m_flNextHintUpdate = gpGlobals->time + UPDATE_INTERVAL;

	std::vector<shown_hint_t> hints;
	const auto add = [&]( CBaseEntity *pEntity, const object_hint_t *hint, const hint_visuals_t &visuals )
	{
		const hint_visual_t *visual = ChooseVisual( visuals, pEntity, pPlayer );
		if( !visual || hints.size() >= MAX_HINTS )
			return;
		const Vector offset = HintPosition( pEntity, pPlayer ) + Vector( 0, 0, hint->verticalOffset ) - pEntity->GetAbsOrigin();
		hints.push_back({ pEntity->entindex(), visual, offset, ( pEntity->pev->absmax - pEntity->pev->absmin ).Length() * visual->scale });
	};

	if( pPlayer->IsAlive( ))
	{
		CBaseEntity *pUsable = pPlayer->FindUseEntity();
		const object_hint_t *usable = pUsable && !FBitSet( pUsable->pev->effects, EF_NODRAW ) ? HintFor( pUsable ) : nullptr;
		if( usable )
			add( pUsable, usable, usable->interaction );
		const bool usableShown = !hints.empty();

		if( g_hintSet.MaxDistance() > 0.0f )
		{
			const Vector eyes = pPlayer->EyePosition();
			UTIL_MakeVectors( pPlayer->pev->v_angle );
			const Vector forward = gpGlobals->v_forward;
			CBaseEntity *pEntity = NULL;
			while(( pEntity = UTIL_FindEntityInSphere( pEntity, pPlayer->GetAbsOrigin(), g_hintSet.MaxDistance( ))) != NULL )
			{
				if( pEntity == pPlayer || ( usableShown && pEntity == pUsable ) || FBitSet( pEntity->pev->effects, EF_NODRAW ))
					continue;
				const object_hint_t *hint = HintFor( pEntity );
				if( !hint || !hint->scan.Any( ))
					continue;
				const Vector delta = pEntity->Center() - eyes;
				const float distance = hint->distance > 0.0f ? hint->distance : PLAYER_SEARCH_RADIUS;
				if( delta.Length() - pEntity->pev->size.Length() * 0.5f <= distance && DotProduct( delta.Normalize(), forward ) > 0.5f && IsVisible( pEntity, pPlayer ))
					add( pEntity, hint, hint->scan );
			}
		}
	}

	for( const shown_hint_t &old : pPlayer->m_shownHints )
	{
		if( std::none_of( hints.begin(), hints.end(), [&]( const shown_hint_t &hint ) { return hint.entity == old.entity; }))
			SendRemoval( pPlayer, old.entity );
	}
	for( shown_hint_t &hint : hints )
	{
		const auto old = std::find_if( pPlayer->m_shownHints.begin(), pPlayer->m_shownHints.end(), [&]( const shown_hint_t &other ) { return other.entity == hint.entity; });
		if( old != pPlayer->m_shownHints.end() && old->visual == hint.visual && ( old->offset - hint.offset ).Length() < 1.0f && fabs( old->size - hint.size ) < 2.0f )
			hint = *old;	// compare with what was sent, not with the last time
		else
			SendHint( pPlayer, hint );
	}
	pPlayer->m_shownHints = std::move( hints );
}
