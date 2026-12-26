/*
 * Keys that several moving brush entities have in common: targets for the start and the end of
 * a movement, and the sounds of locked and unlocked doors and buttons.
 * Names and values of the keys are those of halflife-featureful.
 * Copyright (C) 2026 PrimeXT contributors
 * Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
 * Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
 * SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
 */
#pragma once

enum mover_event_e
{
	MOVER_START = 0,
	MOVER_STOP,
	MOVER_OPENING,
	MOVER_CLOSING,
	MOVER_OPENED,
	MOVER_CLOSED,
	MOVER_EVENTS,
};

struct mover_events_t
{
	string_t	target[MOVER_EVENTS];
	int		state[MOVER_EVENTS];	// 0 off, 1 on, 2 toggle

	bool KeyValue( const KeyValueData *pkvd );
	void Fire( mover_event_e event, CBaseEntity *pActivator, CBaseEntity *pCaller ) const;
};

#define DEFINE_MOVER_EVENTS( member ) \
	DEFINE_KEYFIELD( member.target[MOVER_START], FIELD_STRING, "fireonstart" ), \
	DEFINE_KEYFIELD( member.target[MOVER_STOP], FIELD_STRING, "fireonstop" ), \
	DEFINE_KEYFIELD( member.target[MOVER_OPENING], FIELD_STRING, "fireonopening" ), \
	DEFINE_KEYFIELD( member.target[MOVER_CLOSING], FIELD_STRING, "fireonclosing" ), \
	DEFINE_KEYFIELD( member.target[MOVER_OPENED], FIELD_STRING, "fireonopened" ), \
	DEFINE_KEYFIELD( member.target[MOVER_CLOSED], FIELD_STRING, "fireonclosed" ), \
	DEFINE_KEYFIELD( member.state[MOVER_START], FIELD_INTEGER, "fireonstart_triggerstate" ), \
	DEFINE_KEYFIELD( member.state[MOVER_STOP], FIELD_INTEGER, "fireonstop_triggerstate" ), \
	DEFINE_KEYFIELD( member.state[MOVER_OPENING], FIELD_INTEGER, "fireonopening_triggerstate" ), \
	DEFINE_KEYFIELD( member.state[MOVER_CLOSING], FIELD_INTEGER, "fireonclosing_triggerstate" ), \
	DEFINE_KEYFIELD( member.state[MOVER_OPENED], FIELD_INTEGER, "fireonopened_triggerstate" ), \
	DEFINE_KEYFIELD( member.state[MOVER_CLOSED], FIELD_INTEGER, "fireonclosed_triggerstate" )

struct lock_sound_keys_t
{
	int		lockedSound;		// number of a preset or a file
	int		unlockedSound;
	byte		lockedSentence;		// number of a preset
	byte		unlockedSentence;
	string_t	lockedSoundFile;	// these have priority
	string_t	unlockedSoundFile;
	string_t	lockedSentenceName;
	string_t	unlockedSentenceName;

	bool KeyValue( const KeyValueData *pkvd );
	void Precache( locksound_t &sounds ) const;
};

#define DEFINE_LOCK_SOUND_KEYS( member ) \
	DEFINE_KEYFIELD( member.lockedSound, FIELD_STRING, "locked_sound" ), \
	DEFINE_KEYFIELD( member.unlockedSound, FIELD_STRING, "unlocked_sound" ), \
	DEFINE_KEYFIELD( member.lockedSentence, FIELD_CHARACTER, "locked_sentence" ), \
	DEFINE_KEYFIELD( member.unlockedSentence, FIELD_CHARACTER, "unlocked_sentence" ), \
	DEFINE_KEYFIELD( member.lockedSoundFile, FIELD_STRING, "locked_sound_override" ), \
	DEFINE_KEYFIELD( member.unlockedSoundFile, FIELD_STRING, "unlocked_sound_override" ), \
	DEFINE_KEYFIELD( member.lockedSentenceName, FIELD_STRING, "locked_sentence_override" ), \
	DEFINE_KEYFIELD( member.unlockedSentenceName, FIELD_STRING, "unlocked_sentence_override" )
