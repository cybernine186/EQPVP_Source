/*	EQEMu: Everquest Server Emulator
	Copyright (C) 2001-2002 EQEMu Development Team (http://eqemu.org)

	This program is free software; you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation; version 2 of the License.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY except by those people which sell it, which
	are required to give you total support for your newly bought product;
	without even the implied warranty of MERCHANTABILITY or FITNESS FOR
	A PARTICULAR PURPOSE. See the GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with this program; if not, write to the Free Software
	Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
*/
#ifndef CLIENT_H
#define CLIENT_H

#include <string>

#include "../common/linked_list.h"
#include "../common/timer.h"
//#include "zoneserver.h"

#include "../common/eq_packet_structs.h"
#include "cliententry.h"

#define CLIENT_TIMEOUT 30000

class EQApplicationPacket;
class EQStreamInterface;

class Client {
public:
	Client(EQStreamInterface* ieqs);
	~Client();

	bool	Process();
	void	ReceiveData(uchar* buf, int len);
	void	SendCharInfo();
	void	SendMaxCharCreate();
	void	SendMembership();
	void	SendMembershipSettings();
	void	EnterWorld(bool TryBootup = true);
	void	TellClientZoneUnavailable();
	void	QueuePacket(const EQApplicationPacket* app, bool ack_req = true);
	void	Clearance(int8 response);
	void	SendGuildList();
	void	SendEnterWorld(std::string name);
	void	SendExpansionInfo();
	void	SendLogServer();
	void	SendApproveWorld();
	void	SendPostEnterWorld();
	bool	GenPassKey(char* key);

	inline uint32		GetIP()				{ return ip; }
	inline uint16		GetPort()			{ return port; }
	inline uint32		GetZoneID()			{ return zone_id; }
	inline uint32		GetInstanceID()		{ return instance_id; }
	inline uint32		WaitingForBootup()	{ return zone_waiting_for_bootup; }
	inline const char *	GetAccountName()	{ if (cle) { return cle->AccountName(); } return "NOCLE"; }
	inline int16		GetAdmin()			{ if (cle) { return cle->Admin(); } return 0; }
	inline uint32		GetAccountID()		{ if (cle) { return cle->AccountID(); } return 0; }
	inline uint32		GetWID()			{ if (cle) { return cle->GetID(); } return 0; }
	inline uint32		GetLSID()			{ if (cle) { return cle->LSID(); } return 0; }
	inline const char*	GetLSKey()			{ if (cle) { return cle->GetLSKey(); } return "NOKEY"; }
	inline uint32		GetCharID()			{ return charid; }
	inline const char*	GetCharName()		{ return char_name; }
	inline EQ::versions::ClientVersion	GetClientVersion()	{ return m_ClientVersion; }
	inline ClientListEntry* GetCLE()		{ return cle; }
	inline void			SetCLE(ClientListEntry* iCLE)			{ cle = iCLE; }

	// Anti-Cheat
	bool ChecksumVerificationFinal(uint32 account_id, const char* accountname, uint32 ip = 0);
	bool ChecksumVerificationZoning(uint32 account_id, const char* accountname);
	bool ProcessChecksumPacket(uint32 account_id, const char* accountname, const EQApplicationPacket* app);
	bool ProcessAntiCheatPacket(uint32 account_id, const char* accountname, const EQApplicationPacket* app);
    bool CheckAnticheatLoginInfo(const LoginInfo_Struct *const login_info);
	void ChecksumDump(uint32 accountid, const char* accountname, const EQApplicationPacket* app);
	void UpdateAccountChecksum(uint32 accountid, uint32 ip);
	void UpdateAccountMAC(uint32 accountid, uint32 type, uint64 address, const char* description);
	void SendAnticheatPatches();


private:

	uint32	ip;
	uint16	port;
	uint32	charid;
	char	char_name[64];
	uint32	zone_id;
	uint32	instance_id;
	bool	is_player_zoning;
	Timer	autobootup_timeout;
	uint32	zone_waiting_for_bootup;
	bool	enter_world_triggered;

	// Anti-Cheat
	uint64		AntiCheatChecksum = 2058553997821587;		// AntiCheat Checksum
	uint32		AntiCheatFileChecksum = 0;						// AntiCheat File Checksum
	bool		anticheat_loaded = false;
    bool        AntiCheatLoginInfoCheckPassed = false;
	int8		OP_World_Client_CRC1_Count = 0;
	int8		OP_World_Client_CRC2_Count = 0;
	int8		OP_World_Client_CRC3_Count = 0;
	uint64		OP_World_Client_CRC1_Current = 0;		// eqgame.exe
	uint64		OP_World_Client_CRC2_Current = 0;		// SkillCaps.txt
	uint64		OP_World_Client_CRC3_Current = 0;		// BaseData.txt

	bool StartInTutorial;
	EQ::versions::ClientVersion m_ClientVersion;
	uint32 m_ClientVersionBit;
	bool OPCharCreate(char *name, CharCreate_Struct *cc);

	void SetClassStartingSkills( PlayerProfile_Struct *pp );
	void SetRaceStartingSkills( PlayerProfile_Struct *pp );
	void SetRacialLanguages( PlayerProfile_Struct *pp );
	void SetClassLanguages(PlayerProfile_Struct *pp);

	ClientListEntry* cle;
	Timer	CLE_keepalive_timer;
	Timer	connect;
	bool firstlogin;
	bool seen_character_select;
	bool realfirstlogin;

	bool HandlePacket(const EQApplicationPacket *app);
	bool HandleNameApprovalPacket(const EQApplicationPacket *app);
	bool HandleSendLoginInfoPacket(const EQApplicationPacket *app);
	bool HandleGenerateRandomNamePacket(const EQApplicationPacket *app);
	bool HandleCharacterCreateRequestPacket(const EQApplicationPacket *app);
	bool HandleCharacterCreatePacket(const EQApplicationPacket *app);
	bool HandleEnterWorldPacket(const EQApplicationPacket *app);
	bool HandleDeleteCharacterPacket(const EQApplicationPacket *app);
	bool HandleZoneChangePacket(const EQApplicationPacket *app);
	bool HandleChecksumPacket(const EQApplicationPacket *app);

	EQStreamInterface* eqs;
};

bool CheckCharCreateInfoSoF(CharCreate_Struct *cc);
bool CheckCharCreateInfoTitanium(CharCreate_Struct *cc);

#endif
