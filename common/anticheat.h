
static inline void simple_decrypt(unsigned char* s, unsigned int size)
{
	for (unsigned int m = 0; m < size; ++m)
	{
		unsigned char c = s[m];
		c ^= 0x9e;
		c = ~c;
		c -= m;
		c ^= 0x14;
		c += m;
		c ^= 0xe3;
		c += m;
		c ^= 0x50;
		c += m;
		c = ~c;
		c += 0x17;
		c = ~c;
		c -= m;
		c = ~c;
		c ^= m;
		s[m] = c;
	}
}

static inline void simple_encrypt(unsigned char* s, unsigned int size)
{
	for (unsigned int m = 0; m < size; ++m)
	{
		unsigned char c = s[m];
		c ^= m;
		c = ~c;
		c += m;
		c = ~c;
		c -= 0x17;
		c = ~c;
		c -= m;
		c ^= 0x50;
		c -= m;
		c ^= 0xe3;
		c -= m;
		c ^= 0x14;
		c += m;
		c = ~c;
		c ^= 0x9e;
		s[m] = c;
	}
}

enum cheat_detection {
	CHEAT_DETECTION_CHALLENGE_RESPONSE = 0,
	CHEAT_DETECTION_ANTICHEAT_THREAD_KILLED,
	CHEAT_DETECTION_DEBUGGER_ATTACHED,
	CHEAT_DETECTION_DLLNAME,
	CHEAT_DETECTION_WINDOW_NAME,
	CHEAT_DETECTION_CHILDWINDOW_NAME,
	CHEAT_DETECTION_DOCRACK_MISMATCH,
	CHEAT_DETECTION_HOOKED_ProcessGameEvents,
	CHEAT_DETECTION_HOOKED_EnterZone,
	CHEAT_DETECTION_HOOKED_InterpretCmd,
	CHEAT_DETECTION_HOOKED_SetGameState,
	CHEAT_DETECTION_FILE_CHECKSUM_CHANGED,
	CHEAT_DETECTION_WARP_STACK,
	CHEAT_DETECTION_EQGAME_HANDLE,
	CHEAT_DETECTION_MAX,
	CHEAT_DETECTION_DOCRACK_ApplyPoison, // apply poison while attacking
	CHEAT_DETECTION_DOCRACK_BardClickies, // Bard can click clickies while singing
	CHEAT_DETECTION_DOCRACK_BuyFullInventory, // Buy from merchant with full inventory
	CHEAT_DETECTION_DOCRACK_Levitate, // Levitate, world Z-Axis becomes 1.97
	CHEAT_DETECTION_DOCRACK_AlwaysDaylight, // always daylight
	CHEAT_DETECTION_DOCRACK_DoorsStayOpen, // doors stay open
	CHEAT_DETECTION_DOCRACK_EnduringBreath, // enduring breath
	CHEAT_DETECTION_DOCRACK_NoEnvDamage, // no env dmg
	CHEAT_DETECTION_DOCRACK_HideEvadeWhileAttacking, // hide/evade while attacking
	CHEAT_DETECTION_DOCRACK_ConvertMoneyNoBank, // convert money w/o bank
	CHEAT_DETECTION_DOCRACK_FollowNPC, // follow npcs
	CHEAT_DETECTION_DOCRACK_FollowAnyDistance, // follow any dist
	CHEAT_DETECTION_DOCRACK_HideRun, // hide+run
	CHEAT_DETECTION_DOCRACK_JumpNoEndurance, // jump 0 endurance
	CHEAT_DETECTION_DOCRACK_SeeUnderWaterLava, // see under lava/water
	CHEAT_DETECTION_DOCRACK_NoAccelDecelMount, // no accel/decel mount
	CHEAT_DETECTION_DOCRACK_StopAutoTargetMobs, // stop autotarget mobs that hit you
	CHEAT_DETECTION_DOCRACK_NoBlind, // no blind
	CHEAT_DETECTION_DOCRACK_NoDelayChainJump, // no delay chain jumpin
	CHEAT_DETECTION_DOCRACK_NoEncumber, // no encumber
	CHEAT_DETECTION_DOCRACK_NoMeleePush, // no melee push
	CHEAT_DETECTION_DOCRACK_NoShadowstep, // no shadowstep
	CHEAT_DETECTION_DOCRACK_SkyOff, // sky off
	CHEAT_DETECTION_DOCRACK_NoStun, // no stun
	CHEAT_DETECTION_DOCRACK_AlwaysSunny, // always sunny
	CHEAT_DETECTION_DOCRACK_OpenInvCasting, // open inv while casting
	CHEAT_DETECTION_DOCRACK_RunSpeedNoRoot, // always 100% runspeed (no root etc)
	CHEAT_DETECTION_DOCRACK_SeeInvis, // see invis
	CHEAT_DETECTION_DOCRACK_AnyClassShield, // any class /shield
	CHEAT_DETECTION_DOCRACK_GroupLeaderSpell, // grp leader spell
	CHEAT_DETECTION_DOCRACK_OpeningSpellbookForcesStop, // opening spellbook forces stop
	CHEAT_DETECTION_DOCRACK_MoveItemsCasting, // move items while casting
	CHEAT_DETECTION_DOCRACK_TrainAnyTrainer, // train any trainer
	CHEAT_DETECTION_DOCRACK_Ultravision, // ultravision
	CHEAT_DETECTION_DOCRACK_AssistWhileCasting, // assist while casting
	CHEAT_DETECTION_DOCRACK_HotkeysCasting, // hotkeys while casting
	CHEAT_DETECTION_DOCRACK_WalkUnderWater, // walk under water
	CHEAT_DETECTION_DOCRACK_LockWeightAt24, // lock weight at 24
	CHEAT_DETECTION_DOCRACK_LockSelfInZone  // lock self in zone
};
