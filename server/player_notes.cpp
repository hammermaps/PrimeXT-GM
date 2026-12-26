/*
player_notes.cpp - what the player sees on the screen: inventory, journal and message boxes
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
#include "fx_flags.h"

static void SendItem( CBasePlayer *pPlayer, const char *name, int count, bool pickedUp )
{
	MESSAGE_BEGIN( MSG_ONE, gmsgInventory, NULL, pPlayer->pev );
		WRITE_BYTE( pickedUp ? INVENTORY_SHOW_IN_HISTORY : 0 );
		WRITE_SHORT( count );
		WRITE_STRING( name );
	MESSAGE_END();
}

// Compares with the last state of the client, so nobody who changes the inventory has to care about it.
void CBasePlayer::SendInventory( void )
{
	const string_t SPECIAL_NAMES[SPECIAL_ITEMS] = { MAKE_STRING( "item_antidote" ), MAKE_STRING( "item_radiation" ), MAKE_STRING( "item_adrenaline" ) };
	const int specialCounts[SPECIAL_ITEMS] = { m_rgItems[ITEM_ANTIDOTE], m_iRadcans, m_iAdrenalines };

	for( int i = 0; i < MAX_INVENTORY_ITEMS + SPECIAL_ITEMS; i++ )
	{
		const int special = i - MAX_INVENTORY_ITEMS;
		const string_t name = special >= 0 ? SPECIAL_NAMES[special] : m_iszInventoryItems[i];
		const int count = special >= 0 ? specialCounts[special] : m_iInventoryCounts[i];
		const bool sameName = FStringNull( name ) ? FStringNull( m_iszClientItems[i] )
			: !FStringNull( m_iszClientItems[i] ) && FStrEq( STRING( name ), STRING( m_iszClientItems[i] ));
		if( sameName && count == m_iClientItemCounts[i] )
			continue;

		if( !sameName && !FStringNull( m_iszClientItems[i] ) && !InventoryCount( STRING( m_iszClientItems[i] )))
			SendItem( this, STRING( m_iszClientItems[i] ), 0, false );
		if( !FStringNull( name ))	// item_antidote and so on have told about the pickup already
			SendItem( this, STRING( name ), count, special < 0 && !m_bSilentInventory && count > ( sameName ? m_iClientItemCounts[i] : 0 ));
		m_iszClientItems[i] = name;
		m_iClientItemCounts[i] = count;
	}
	m_bSilentInventory = false;
}

static void SendJournalRecord( CBasePlayer *pPlayer, string_t section, string_t record, bool notify )
{
	MESSAGE_BEGIN( MSG_ONE, gmsgJournal, NULL, pPlayer->pev );
		WRITE_BYTE( notify );
		WRITE_STRING( STRING( section ));
		WRITE_STRING( STRING( record ));
	MESSAGE_END();
}

void CBasePlayer::AddJournalRecord( string_t section, string_t record, bool notify )
{
	int index = -1;
	for( int i = 0; i < MAX_JOURNAL_SECTIONS; i++ )
	{
		if( FStringNull( m_iszJournalSections[i] ))
		{
			if( index < 0 )
				index = i;
		}
		else if( !Q_stricmp( STRING( m_iszJournalSections[i] ), STRING( section )))
		{
			index = i;
			break;
		}
	}
	if( index < 0 )
	{
		ALERT( at_warning, "journal: at most %d sections, \"%s\" is ignored\n", MAX_JOURNAL_SECTIONS, STRING( section ));
		return;
	}
	m_iszJournalSections[index] = FStringNull( record ) ? iStringNull : section;
	m_iszJournalRecords[index] = record;
	SendJournalRecord( this, section, record, notify );
}

static void SendMessageBox( CBasePlayer *pPlayer, int index, const char *text )	// NULL closes it
{
	MESSAGE_BEGIN( MSG_ONE, gmsgMessageBox, NULL, pPlayer->pev );
		WRITE_BYTE( text != NULL );
		WRITE_LONG( index );
		if( text )
			WRITE_STRING( text );
	MESSAGE_END();
}

void CBasePlayer::ShowMessageBox( CBaseEntity *pMessageBox, const Vector &origin, float distance )
{
	int index = 0;
	while( index < MAX_MESSAGE_BOXES && m_hMessageBoxes[index] != NULL && m_hMessageBoxes[index] != pMessageBox )
		index++;
	if( index == MAX_MESSAGE_BOXES )
	{
		ALERT( at_warning, "%s \"%s\": the player has %d open message boxes already\n", pMessageBox->GetClassname(), pMessageBox->GetTargetname(), MAX_MESSAGE_BOXES );
		return;
	}
	m_hMessageBoxes[index] = pMessageBox;
	m_vecMessageBoxOrigins[index] = origin;
	m_flMessageBoxDistances[index] = distance;
	SendMessageBox( this, pMessageBox->entindex(), STRING( pMessageBox->pev->message ));
}

void CBasePlayer::CloseMessageBox( int entityIndex )
{
	for( EHANDLE &box : m_hMessageBoxes )
	{
		if( box != NULL && box->entindex() == entityIndex )
			box = NULL;
	}
}

void CBasePlayer::CheckMessageBoxes( void )
{
	for( int i = 0; i < MAX_MESSAGE_BOXES; i++ )
	{
		if( m_hMessageBoxes[i] == NULL || m_flMessageBoxDistances[i] <= 0.0f
			|| ( GetAbsOrigin() - m_vecMessageBoxOrigins[i] ).Length() <= m_flMessageBoxDistances[i] )
			continue;
		SendMessageBox( this, m_hMessageBoxes[i]->entindex(), NULL );
		m_hMessageBoxes[i] = NULL;
	}
}

void CBasePlayer::ResendNotes( void )
{
	memset( m_iszClientItems, 0, sizeof( m_iszClientItems ));
	memset( m_iClientItemCounts, 0, sizeof( m_iClientItemCounts ));
	m_bSilentInventory = true;
	m_shownHints.clear();
	m_flNextHintUpdate = 0.0f;

	for( int i = 0; i < MAX_JOURNAL_SECTIONS; i++ )
	{
		if( !FStringNull( m_iszJournalSections[i] ))
			SendJournalRecord( this, m_iszJournalSections[i], m_iszJournalRecords[i], false );
	}
	for( EHANDLE &box : m_hMessageBoxes )
	{
		if( box != NULL )
			SendMessageBox( this, box->entindex(), STRING( box->pev->message ));
	}
}
