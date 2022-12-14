
static inline void random_string(char str[], int length)
{
	//hexadecimal characters
	char hex_characters[] = { '0','1','2','3','4','5','6','7','8','9','A','B','C','D','E','F','G','H','I','J','K','L','M','N','O','P','Q','R','S','T','U','V','W','X','Y','Z'};

	int i;
	for (i = 0;i < length;i++)
	{
		str[i] = hex_characters[rand() % 36];
	}
	str[length] = 0;
}

inline std::string random_string2(size_t length) {
	auto randchar = []() -> char {
		const char charset[] = "0123456789"
			"ABCDEFGHIJKLMNOPQRSTUVWXYZ"
			"abcdefghijklmnopqrstuvwxyz";
		const size_t max_index = (sizeof(charset) - 1);
		return charset[static_cast<size_t>(std::rand()) % max_index];
	};
	std::string str(length, 0);
	std::generate_n(str.begin(), length, randchar);
	return str;
}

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
	CHEAT_DETECTION_FILE_CHECKSUM_CHANGED,
	CHEAT_DETECTION_WINDOW_NAME,
	CHEAT_DETECTION_CHILDWINDOW_NAME,
	CHEAT_DETECTION_DOCRACK_MISMATCH,
	CHEAT_DETECTION_HOOKED_MemChecker0, //__MemChecker0_x
	CHEAT_DETECTION_HOOKED_MemChecker1, //__MemChecker1_x
	CHEAT_DETECTION_HOOKED_MemChecker2, //__MemChecker2_x
	CHEAT_DETECTION_HOOKED_MemChecker3, //__MemChecker3_x
	CHEAT_DETECTION_HOOKED_MemChecker4, //__MemChecker4_x
	CHEAT_DETECTION_HOOKED_AC2, //__AC2_x
	CHEAT_DETECTION_HOOKED_AC3, //__AC3_x
	CHEAT_DETECTION_HOOKED_AC4, //__AC4_x
	CHEAT_DETECTION_HOOKED_AC5, //__AC5_x
	CHEAT_DETECTION_HOOKED_AC6, //__AC6_x
	CHEAT_DETECTION_HOOKED_AC7, //__AC7_x
	CHEAT_DETECTION_HOOKED_LoadFrontEnd, //__LoadFrontEnd_x
	CHEAT_DETECTION_HOOKED_ProcessGameEvents, //__ProcessGameEvents_x
	CHEAT_DETECTION_HOOKED_DrawNetStatus, //DrawNetStatus_x
	CHEAT_DETECTION_HOOKED_CDisplay__CleanGameUI, //CDisplay__CleanGameUI_x
	CHEAT_DETECTION_HOOKED_CDisplay__GetClickedActor, //CDisplay__GetClickedActor_x
	CHEAT_DETECTION_HOOKED_CDisplay__ReloadUI, //CDisplay__ReloadUI_x
	CHEAT_DETECTION_HOOKED_CEverQuest__DoTellWindow, //CEverQuest__DoTellWindow_x
	CHEAT_DETECTION_HOOKED_CEverQuest__dsp_chat, //CEverQuest__dsp_chat_x
	CHEAT_DETECTION_HOOKED_CEverQuest__Emote, //CEverQuest__Emote_x
	CHEAT_DETECTION_HOOKED_CEverQuest__EnterZone, //CEverQuest__EnterZone_x
	CHEAT_DETECTION_HOOKED_CEverQuest__InterpretCmd, //CEverQuest__InterpretCmd_x
	CHEAT_DETECTION_HOOKED_CEverQuest__SetGameState, //CEverQuest__SetGameState_x
	CHEAT_DETECTION_HOOKED_CEverQuest__UPCNotificationFlush, //CEverQuest__UPCNotificationFlush_x
	CHEAT_DETECTION_HOOKED_CInvSlotWnd__DrawTooltip, //CInvSlotWnd__DrawTooltip_x
	CHEAT_DETECTION_HOOKED_CItemDisplayWnd__SetSpell, //CItemDisplayWnd__SetSpell_x
	CHEAT_DETECTION_HOOKED_CItemDisplayWnd__UpdateStrings, //CItemDisplayWnd__UpdateStrings_x
	CHEAT_DETECTION_HOOKED_CLabel__Draw, //CLabel__Draw_x
	CHEAT_DETECTION_HOOKED_CMapViewWnd__CMapViewWnd, //CMapViewWnd__CMapViewWnd_x
	CHEAT_DETECTION_HOOKED_CObfuscator__doit, //CObfuscator__doit_x
	CHEAT_DETECTION_HOOKED_CSidlManager__CreateLabel, //CSidlManager__CreateLabel_x
	CHEAT_DETECTION_HOOKED_CSidlScreenWnd__Init1, //CSidlScreenWnd__Init1_x
	CHEAT_DETECTION_HOOKED_CXMLSOMDocumentBase__XMLRead, //CXMLSOMDocumentBase__XMLRead_x
	CHEAT_DETECTION_HOOKED_CXWndManager__RemoveWnd, //CXWndManager__RemoveWnd_x
	CHEAT_DETECTION_HOOKED_EQItemList__add_item, //EQItemList__add_item_x
	CHEAT_DETECTION_HOOKED_EQItemList__delete_item, //EQItemList__delete_item_x
	CHEAT_DETECTION_HOOKED_EQItemList__FreeItemList, //EQItemList__FreeItemList_x
	CHEAT_DETECTION_HOOKED_EQPlayer__dEQPlayer, //EQPlayer__dEQPlayer_x
	CHEAT_DETECTION_HOOKED_EQPlayer__EQPlayer, //EQPlayer__EQPlayer_x
	CHEAT_DETECTION_HOOKED_EQPlayer__SetNameSpriteState, //EQPlayer__SetNameSpriteState_x
	CHEAT_DETECTION_HOOKED_EQPlayer__SetNameSpriteTint, //EQPlayer__SetNameSpriteTint_x
	CHEAT_DETECTION_HOOKED_KeypressHandler__ClearCommandStateArray, //KeypressHandler__ClearCommandStateArray_x
	CHEAT_DETECTION_HOOKED_KeypressHandler__HandleKeyDown, //KeypressHandler__HandleKeyDown_x
	CHEAT_DETECTION_HOOKED_KeypressHandler__HandleKeyUp, //KeypressHandler__HandleKeyUp_x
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
	CHEAT_DETECTION_DOCRACK_LockSelfInZone,  // lock self in zone
	CHEAT_DETECTION_MAX = CHEAT_DETECTION_DOCRACK_LockSelfInZone
};

static inline const char* cheat_detection_desc(int cheat)
{
	switch (cheat)
	{
	case 0: { return "CHEAT_DETECTION_CHALLENGE_RESPONSE"; break; }
	case 1: { return "CHEAT_DETECTION_ANTICHEAT_THREAD_KILLED"; break; }
	case 2: { return "CHEAT_DETECTION_DEBUGGER_ATTACHED"; break; }
	case 3: { return "CHEAT_DETECTION_DLLNAME"; break; }
	case 4: { return "CHEAT_DETECTION_FILE_CHECKSUM_CHANGED"; break; }
	case 5: { return "CHEAT_DETECTION_WINDOW_NAME"; break; }
	case 6: { return "CHEAT_DETECTION_CHILDWINDOW_NAME"; break; }
	case 7: { return "CHEAT_DETECTION_DOCRACK_MISMATCH"; break; }
	case 8: { return "CHEAT_DETECTION_HOOKED_MemChecker0"; break; }
	case 9: { return "CHEAT_DETECTION_HOOKED_MemChecker1"; break; }
	case 10: { return "CHEAT_DETECTION_HOOKED_MemChecker2"; break; }
	case 11: { return "CHEAT_DETECTION_HOOKED_MemChecker3"; break; }
	case 12: { return "CHEAT_DETECTION_HOOKED_MemChecker4"; break; }
	case 13: { return "CHEAT_DETECTION_HOOKED_AC2"; break; }
	case 14: { return "CHEAT_DETECTION_HOOKED_AC3"; break; }
	case 15: { return "CHEAT_DETECTION_HOOKED_AC4"; break; }
	case 16: { return "CHEAT_DETECTION_HOOKED_AC5"; break; }
	case 17: { return "CHEAT_DETECTION_HOOKED_AC6"; break; }
	case 18: { return "CHEAT_DETECTION_HOOKED_AC7"; break; }
	case 19: { return "CHEAT_DETECTION_HOOKED_LoadFrontEnd"; break; }
	case 20: { return "CHEAT_DETECTION_HOOKED_ProcessGameEvents"; break; }
	case 21: { return "CHEAT_DETECTION_HOOKED_DrawNetStatus"; break; }
	case 22: { return "CHEAT_DETECTION_HOOKED_CDisplay__CleanGameUI"; break; }
	case 23: { return "CHEAT_DETECTION_HOOKED_CDisplay__GetClickedActor"; break; }
	case 24: { return "CHEAT_DETECTION_HOOKED_CDisplay__ReloadUI"; break; }
	case 25: { return "CHEAT_DETECTION_HOOKED_CEverQuest__DoTellWindow"; break; }
	case 26: { return "CHEAT_DETECTION_HOOKED_CEverQuest__dsp_chat"; break; }
	case 27: { return "CHEAT_DETECTION_HOOKED_CEverQuest__Emote"; break; }
	case 28: { return "CHEAT_DETECTION_HOOKED_CEverQuest__EnterZone"; break; }
	case 29: { return "CHEAT_DETECTION_HOOKED_CEverQuest__InterpretCmd"; break; }
	case 30: { return "CHEAT_DETECTION_HOOKED_CEverQuest__SetGameState"; break; }
	case 31: { return "CHEAT_DETECTION_HOOKED_CEverQuest__UPCNotificationFlush"; break; }
	case 32: { return "CHEAT_DETECTION_HOOKED_CInvSlotWnd__DrawTooltip"; break; }
	case 33: { return "CHEAT_DETECTION_HOOKED_CItemDisplayWnd__SetSpell"; break; }
	case 34: { return "CHEAT_DETECTION_HOOKED_CItemDisplayWnd__UpdateStrings"; break; }
	case 35: { return "CHEAT_DETECTION_HOOKED_CLabel__Draw"; break; }
	case 36: { return "CHEAT_DETECTION_HOOKED_CMapViewWnd__CMapViewWnd"; break; }
	case 37: { return "CHEAT_DETECTION_HOOKED_CObfuscator__doit"; break; }
	case 38: { return "CHEAT_DETECTION_HOOKED_CSidlManager__CreateLabel"; break; }
	case 39: { return "CHEAT_DETECTION_HOOKED_CSidlScreenWnd__Init1"; break; }
	case 40: { return "CHEAT_DETECTION_HOOKED_CXMLSOMDocumentBase__XMLRead"; break; }
	case 41: { return "CHEAT_DETECTION_HOOKED_CXWndManager__RemoveWnd"; break; }
	case 42: { return "CHEAT_DETECTION_HOOKED_EQItemList__add_item"; break; }
	case 43: { return "CHEAT_DETECTION_HOOKED_EQItemList__delete_item"; break; }
	case 44: { return "CHEAT_DETECTION_HOOKED_EQItemList__FreeItemList"; break; }
	case 45: { return "CHEAT_DETECTION_HOOKED_EQPlayer__dEQPlayer"; break; }
	case 46: { return "CHEAT_DETECTION_HOOKED_EQPlayer__EQPlayer"; break; }
	case 47: { return "CHEAT_DETECTION_HOOKED_EQPlayer__SetNameSpriteState"; break; }
	case 48: { return "CHEAT_DETECTION_HOOKED_EQPlayer__SetNameSpriteTint"; break; }
	case 49: { return "CHEAT_DETECTION_HOOKED_KeypressHandler__ClearCommandStateArray"; break; }
	case 50: { return "CHEAT_DETECTION_HOOKED_KeypressHandler__HandleKeyDown"; break; }
	case 51: { return "CHEAT_DETECTION_HOOKED_KeypressHandler__HandleKeyUp"; break; }
	case 52: { return "CHEAT_DETECTION_DOCRACK_ApplyPoison"; break; }
	case 53: { return "CHEAT_DETECTION_DOCRACK_BardClickies"; break; }
	case 54: { return "CHEAT_DETECTION_DOCRACK_BuyFullInventory"; break; }
	case 55: { return "CHEAT_DETECTION_DOCRACK_Levitate"; break; }
	case 56: { return "CHEAT_DETECTION_DOCRACK_AlwaysDaylight"; break; }
	case 57: { return "CHEAT_DETECTION_DOCRACK_DoorsStayOpen"; break; }
	case 58: { return "CHEAT_DETECTION_DOCRACK_EnduringBreath"; break; }
	case 59: { return "CHEAT_DETECTION_DOCRACK_NoEnvDamage"; break; }
	case 60: { return "CHEAT_DETECTION_DOCRACK_HideEvadeWhileAttacking"; break; }
	case 61: { return "CHEAT_DETECTION_DOCRACK_ConvertMoneyNoBank"; break; }
	case 62: { return "CHEAT_DETECTION_DOCRACK_FollowNPC"; break; }
	case 63: { return "CHEAT_DETECTION_DOCRACK_FollowAnyDistance"; break; }
	case 64: { return "CHEAT_DETECTION_DOCRACK_HideRun"; break; }
	case 65: { return "CHEAT_DETECTION_DOCRACK_JumpNoEndurance"; break; }
	case 66: { return "CHEAT_DETECTION_DOCRACK_SeeUnderWaterLava"; break; }
	case 67: { return "CHEAT_DETECTION_DOCRACK_NoAccelDecelMount"; break; }
	case 68: { return "CHEAT_DETECTION_DOCRACK_StopAutoTargetMobs"; break; }
	case 69: { return "CHEAT_DETECTION_DOCRACK_NoBlind"; break; }
	case 70: { return "CHEAT_DETECTION_DOCRACK_NoDelayChainJump"; break; }
	case 71: { return "CHEAT_DETECTION_DOCRACK_NoEncumber"; break; }
	case 72: { return "CHEAT_DETECTION_DOCRACK_NoMeleePush"; break; }
	case 73: { return "CHEAT_DETECTION_DOCRACK_NoShadowstep"; break; }
	case 74: { return "CHEAT_DETECTION_DOCRACK_SkyOff"; break; }
	case 75: { return "CHEAT_DETECTION_DOCRACK_NoStun"; break; }
	case 76: { return "CHEAT_DETECTION_DOCRACK_AlwaysSunny"; break; }
	case 77: { return "CHEAT_DETECTION_DOCRACK_OpenInvCasting"; break; }
	case 78: { return "CHEAT_DETECTION_DOCRACK_RunSpeedNoRoot"; break; }
	case 79: { return "CHEAT_DETECTION_DOCRACK_SeeInvis"; break; }
	case 80: { return "CHEAT_DETECTION_DOCRACK_AnyClassShield"; break; }
	case 81: { return "CHEAT_DETECTION_DOCRACK_GroupLeaderSpell"; break; }
	case 82: { return "CHEAT_DETECTION_DOCRACK_OpeningSpellbookForcesStop"; break; }
	case 83: { return "CHEAT_DETECTION_DOCRACK_MoveItemsCasting"; break; }
	case 84: { return "CHEAT_DETECTION_DOCRACK_TrainAnyTrainer"; break; }
	case 85: { return "CHEAT_DETECTION_DOCRACK_Ultravision"; break; }
	case 86: { return "CHEAT_DETECTION_DOCRACK_AssistWhileCasting"; break; }
	case 87: { return "CHEAT_DETECTION_DOCRACK_HotkeysCasting"; break; }
	case 88: { return "CHEAT_DETECTION_DOCRACK_WalkUnderWater"; break; }
	case 89: { return "CHEAT_DETECTION_DOCRACK_LockWeightAt24"; break; }
	case 90: { return "CHEAT_DETECTION_DOCRACK_LockSelfInZone"; break; }
	default: { return "UNKNOWN"; break; }
	};
}
