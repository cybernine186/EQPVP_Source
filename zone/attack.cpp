/*	EQEMu: Everquest Server Emulator
Copyright (C) 2001-2002 EQEMu Development Team (http://eqemulator.net)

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

#include "guild_mgr.h"

#include "../common/global_define.h"
#include "../common/eq_constants.h"
#include "../common/eq_packet_structs.h"
#include "../common/rulesys.h"
#include "../common/skills.h"
#include "../common/spdat.h"
#include "../common/string_util.h"
#include "../common/data_verification.h"
#include "../common/misc_functions.h"
#include "queryserv.h"
#include "quest_parser_collection.h"
#include "string_ids.h"
#include "water_map.h"
#include "worldserver.h"
#include "zone.h"
#include "lua_parser.h"
#include "fastmath.h"
#include "mob.h"
#include "npc.h"
#include "roz/elo.hpp"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef BOTS
#include "bot.h"
#endif

extern QueryServ* QServ;
extern WorldServer worldserver;
extern FastMath g_Math;

#ifdef _WINDOWS
#define snprintf	_snprintf
#define strncasecmp	_strnicmp
#define strcasecmp	_stricmp
#endif

extern EntityList entity_list;
extern Zone* zone;

EQ::skills::SkillType Mob::AttackAnimation(int Hand, const EQ::ItemInstance* weapon, EQ::skills::SkillType skillinuse)
{
	// Determine animation
	int type = 0;
	if (weapon && weapon->IsClassCommon()) {
		const EQ::ItemData* item = weapon->GetItem();

		Log(Logs::Detail, Logs::Attack, "Weapon skill : %i", item->ItemType);

		switch (item->ItemType) {
		case EQ::item::ItemType1HSlash: // 1H Slashing
			skillinuse = EQ::skills::Skill1HSlashing;
			type = anim1HWeapon;
			break;
		case EQ::item::ItemType2HSlash: // 2H Slashing
			skillinuse = EQ::skills::Skill2HSlashing;
			type = anim2HSlashing;
			break;
		case EQ::item::ItemType1HPiercing: // Piercing
			skillinuse = EQ::skills::Skill1HPiercing;
			type = anim1HPiercing;
			break;
		case EQ::item::ItemType1HBlunt: // 1H Blunt
			skillinuse = EQ::skills::Skill1HBlunt;
			type = anim1HWeapon;
			break;
		case EQ::item::ItemType2HBlunt: // 2H Blunt
			skillinuse = EQ::skills::Skill2HBlunt;
			type = anim2HWeapon; //anim2HWeapon
			break;
		case EQ::item::ItemType2HPiercing: // 2H Piercing
			if (IsClient() && CastToClient()->ClientVersion() < EQ::versions::ClientVersion::RoF2)
				skillinuse = EQ::skills::Skill1HPiercing;
			else
				skillinuse = EQ::skills::Skill2HPiercing;
			type = anim2HWeapon;
			break;
		case EQ::item::ItemTypeMartial:
			skillinuse = EQ::skills::SkillHandtoHand;
			type = animHand2Hand;
			break;
		default:
			skillinuse = EQ::skills::SkillHandtoHand;
			type = animHand2Hand;
			break;
		}// switch
	}
	else if (IsNPC()) {
		switch (skillinuse) {
		case EQ::skills::Skill1HSlashing: // 1H Slashing
			type = anim1HWeapon;
			break;
		case EQ::skills::Skill2HSlashing: // 2H Slashing
			type = anim2HSlashing;
			break;
		case EQ::skills::Skill1HPiercing: // Piercing
			type = anim1HPiercing;
			break;
		case EQ::skills::Skill1HBlunt: // 1H Blunt
			type = anim1HWeapon;
			break;
		case EQ::skills::Skill2HBlunt: // 2H Blunt
			type = anim2HWeapon; //anim2HWeapon
			break;
		case EQ::skills::Skill2HPiercing: // 2H Piercing
			type = anim2HWeapon;
			break;
		case EQ::skills::SkillHandtoHand:
			type = animHand2Hand;
			break;
		default:
			type = animHand2Hand;
			break;
		}// switch
	}
	else {
		skillinuse = EQ::skills::SkillHandtoHand;
		type = animHand2Hand;
	}

	// If we're attacking with the secondary hand, play the dual wield anim
	if (Hand == EQ::invslot::slotSecondary)	// DW anim
		type = animDualWield;

	DoAnim(type, 0, false);

	return skillinuse;
}

int Mob::compute_tohit(EQ::skills::SkillType skillinuse)
{
	int tohit = GetSkill(EQ::skills::SkillOffense) + 7;
	tohit += GetSkill(skillinuse);
	if (IsNPC())
		tohit += CastToNPC()->GetAccuracyRating();
	if (IsClient()) {
		double reduction = CastToClient()->m_pp.intoxication / 2.0;
		if (reduction > 20.0) {
			reduction = std::min((110 - reduction) / 100.0, 1.0);
			tohit = reduction * static_cast<double>(tohit);
		}
		else if (IsBerserk()) {
			tohit += (GetLevel() * 2) / 5;
		}
	}
	return std::max(tohit, 1);
}

// return -1 in cases that always hit
int Mob::GetTotalToHit(EQ::skills::SkillType skill, int chance_mod)
{
	if (chance_mod >= 10000) // override for stuff like SE_SkillAttack
		return -1;

	// calculate attacker's accuracy
	auto accuracy = compute_tohit(skill) + 10; // add 10 in case the NPC's stats are fucked
	if (chance_mod > 0) // multiplier
		accuracy *= chance_mod;

	// Torven parsed an apparent constant of 1.2 somewhere in here * 6 / 5 looks eqmathy to me!
	// new test clients have 121 / 100
	accuracy = (accuracy * 121) / 100;

	// unsure on the stacking order of these effects, rather hard to parse
	// item mod2 accuracy isn't applied to range? Theory crafting and parses back it up I guess
	// mod2 accuracy -- flat bonus
	if (skill != EQ::skills::SkillArchery && skill != EQ::skills::SkillThrowing)
		accuracy += itembonuses.HitChance;

	// 216 Melee Accuracy Amt aka SE_Accuracy -- flat bonus
	accuracy += itembonuses.Accuracy[EQ::skills::HIGHEST_SKILL + 1] +
		aabonuses.Accuracy[EQ::skills::HIGHEST_SKILL + 1] +
		spellbonuses.Accuracy[EQ::skills::HIGHEST_SKILL + 1] +
		itembonuses.Accuracy[skill] +
		aabonuses.Accuracy[skill] +
		spellbonuses.Accuracy[skill];

	// auto hit discs (and looks like there are some autohit AAs)
	if (spellbonuses.HitChanceEffect[skill] >= 10000 || aabonuses.HitChanceEffect[skill] >= 10000)
		return -1;

	if (spellbonuses.HitChanceEffect[EQ::skills::HIGHEST_SKILL + 1] >= 10000)
		return -1;

	// 184 Accuracy % aka SE_HitChance -- percentage increase
	auto hit_bonus = itembonuses.HitChanceEffect[EQ::skills::HIGHEST_SKILL + 1] +
		aabonuses.HitChanceEffect[EQ::skills::HIGHEST_SKILL + 1] +
		spellbonuses.HitChanceEffect[EQ::skills::HIGHEST_SKILL + 1] +
		itembonuses.HitChanceEffect[skill] +
		aabonuses.HitChanceEffect[skill] +
		spellbonuses.HitChanceEffect[skill];

	accuracy = (accuracy * (100 + hit_bonus)) / 100;

	// TODO: April 2003 added an archery/throwing PVP accuracy penalty while moving, should be in here some where,
	// but PVP is less important so I haven't tried parsing it at all

	// There is also 110 Ranger Archery Accuracy % which should probably be in here some where, but it's not in any spells/aas
	// Name implies it's a percentage increase, if one wishes to implement, do it like the hit_bonus above but limited to ranger archery

	// There is also 183 UNUSED - Skill Increase Chance which devs say isn't used at all in code, but some spells reference it
	// I do not recommend implementing this once since there are spells that use it which would make this not live-like with default spell files
	return accuracy;
}

// based on dev quotes
// the AGI bonus has actually drastically changed from classic
int Mob::compute_defense()
{
	int defense = GetSkill(EQ::skills::SkillDefense) * 400 / 225;
	defense += (8000 * (GetAGI() - 40)) / 36000;
	if (IsClient())
		defense += CastToClient()->GetHeroicAGI() / 10;

	defense += itembonuses.AvoidMeleeChance; // item mod2
	if (IsNPC())
		defense += CastToNPC()->GetAvoidanceRating();

	if (IsClient()) {
		double reduction = CastToClient()->m_pp.intoxication / 2.0;
		if (reduction > 20.0) {
			reduction = std::min((110 - reduction) / 100.0, 1.0);
			defense = reduction * static_cast<double>(defense);
		}
	}

	return std::max(1, defense);
}

// return -1 in cases that always miss
int Mob::GetTotalDefense()
{
	auto avoidance = compute_defense() + 10; // add 10 in case the NPC's stats are fucked
	auto evasion_bonus = spellbonuses.AvoidMeleeChanceEffect; // we check this first since it has a special case
	if (evasion_bonus >= 10000)
		return -1;
	//
	// 172 Evasion aka SE_AvoidMeleeChance
	evasion_bonus += itembonuses.AvoidMeleeChanceEffect + aabonuses.AvoidMeleeChanceEffect; // item bonus here isn't mod2 avoidance

	Mob *owner = nullptr;
	if (IsPet())
		owner = GetOwner();
	else if (IsNPC() && CastToNPC()->GetSwarmOwner())
		owner = entity_list.GetMobID(CastToNPC()->GetSwarmOwner());

	if (owner) // 215 Pet Avoidance % aka SE_PetAvoidance
		evasion_bonus += owner->aabonuses.PetAvoidance + owner->spellbonuses.PetAvoidance + owner->itembonuses.PetAvoidance;

	// Evasion is a percentage bonus according to AA descriptions
	if (evasion_bonus)
		avoidance = (avoidance * (100 + evasion_bonus)) / 100;

	if (IsClient() && IsAffectedByBuff(4501))
		avoidance /= 2;

	return avoidance;
}

// called when a mob is attacked, does the checks to see if it's a hit
// and does other mitigation checks. 'this' is the mob being attacked.
bool Mob::CheckHitChance(Mob* other, DamageHitInfo &hit)
{
#ifdef LUA_EQEMU
	bool lua_ret = false;
	bool ignoreDefault = false;
	lua_ret = LuaParser::Instance()->CheckHitChance(this, other, hit, ignoreDefault);

	if (ignoreDefault) {
		return lua_ret;
	}
#endif

	Mob *attacker = other;
	Mob *defender = this;
	Log(Logs::Detail, Logs::Attack, "CheckHitChance(%s) attacked by %s", defender->GetName(), attacker->GetName());

	if (defender->IsClient() && defender->CastToClient()->IsSitting())
		return true;

	auto avoidance = defender->GetTotalDefense();
	if (avoidance == -1) // some sort of auto avoid disc
		return false;

	auto accuracy = hit.tohit;
	if (accuracy == -1)
		return true;

	// so now we roll!
	// relevant dev quote:
	// Then your chance to simply avoid the attack is checked (defender's avoidance roll beat the attacker's accuracy roll.)
	int tohit_roll = zone->random.Roll0(accuracy);
	int avoid_roll = zone->random.Roll0(avoidance);
	Log(Logs::Detail, Logs::Attack, "CheckHitChance accuracy(%d => %d) avoidance(%d => %d)", accuracy, tohit_roll, avoidance, avoid_roll);

	// tie breaker? Don't want to be biased any one way
	if (tohit_roll == avoid_roll)
		return zone->random.Roll(50);
	return tohit_roll > avoid_roll;
}

bool Mob::AvoidDamage(Mob *other, DamageHitInfo &hit)
{
#ifdef LUA_EQEMU
	bool lua_ret = false;
	bool ignoreDefault = false;
	lua_ret = LuaParser::Instance()->AvoidDamage(this, other, hit, ignoreDefault);

	if (ignoreDefault) {
		return lua_ret;
	}
#endif

	/* called when a mob is attacked, does the checks to see if it's a hit
	* and does other mitigation checks. 'this' is the mob being attacked.
	*
	* special return values:
	* -1 - block
	* -2 - parry
	* -3 - riposte
	* -4 - dodge
	*
	*/

	/* Order according to current (SoF+?) dev quotes:
	* https://forums.daybreakgames.com/eq/index.php?threads/test-update-06-10-15.223510/page-2#post-3261772
	* https://forums.daybreakgames.com/eq/index.php?threads/test-update-06-10-15.223510/page-2#post-3268227
	* Riposte 50, hDEX, must have weapon/fists, doesn't work on archery/throwing
	* Block 25, hDEX, works on archery/throwing, behind block done here if back to attacker base1 is chance
	* Parry 45, hDEX, doesn't work on throwing/archery, must be facing target
	* Dodge 45, hAGI, works on archery/throwing, monks can dodge attacks from behind
	* Shield Block, rand base1
	* Staff Block, rand base1
	*    regular strike through
	*    avoiding the attack (CheckHitChance)
	* As soon as one succeeds, none of the rest are checked
	*
	* Formula (all int math)
	* (posted for parry, assume rest at the same)
	* Chance = (((SKILL + 100) + [((SKILL+100) * SPA(175).Base1) / 100]) / 45) + [(hDex / 25) - min([hDex / 25], hStrikethrough)].
	* hStrikethrough is a mob stat that was added to counter the bonuses of heroic stats
	* Number rolled against 100, if the chance is greater than 100 it happens 100% of time
	*
	* Things with 10k accuracy mods can be avoided with these skills qq
	*/
	Mob *attacker = other;
	Mob *defender = this;

	bool InFront = !attacker->BehindMob(this, attacker->GetX(), attacker->GetY());

	/*
	This special ability adds a negative modifer to the defenders riposte/block/parry/chance
	therefore reducing the defenders chance to successfully avoid the melee attack. At present
	time this is the only way to fine tune counter these mods on players. This may
	ultimately end up being more useful as fields in npc_types.
	*/

	int counter_all = 0;
	int counter_riposte = 0;
	int counter_block = 0;
	int counter_parry = 0;
	int counter_dodge = 0;

	if (attacker->GetSpecialAbility(COUNTER_AVOID_DAMAGE)) {
		counter_all = attacker->GetSpecialAbilityParam(COUNTER_AVOID_DAMAGE, 0);
		counter_riposte = attacker->GetSpecialAbilityParam(COUNTER_AVOID_DAMAGE, 1);
		counter_block = attacker->GetSpecialAbilityParam(COUNTER_AVOID_DAMAGE, 2);
		counter_parry = attacker->GetSpecialAbilityParam(COUNTER_AVOID_DAMAGE, 3);
		counter_dodge = attacker->GetSpecialAbilityParam(COUNTER_AVOID_DAMAGE, 4);
	}

	// riposte -- it may seem crazy, but if the attacker has SPA 173 on them, they are immune to Ripo
	bool ImmuneRipo = attacker->aabonuses.RiposteChance || attacker->spellbonuses.RiposteChance || attacker->itembonuses.RiposteChance || attacker->IsEnraged();
	// Need to check if we have something in MainHand to actually attack with (or fists)
	/* LATER ERA
	if (hit.hand != EQ::invslot::slotRange && (CanThisClassRiposte() || IsEnraged()) && InFront && !ImmuneRipo) {
		if (IsClient() && CastToClient()->IsSitting()) {
			return false;
		}
		if (IsEnraged()) {
			hit.damage_done = DMG_RIPOSTED;
			LogCombat("I am enraged, riposting frontal attack");
			return true;
		}
		if (IsClient())
			CastToClient()->CheckIncreaseSkill(EQ::skills::SkillRiposte, other, -10);
		// check auto discs ... I guess aa/items too :P
		if (spellbonuses.RiposteChance == 10000 || aabonuses.RiposteChance == 10000 || itembonuses.RiposteChance == 10000) {
			hit.damage_done = DMG_RIPOSTED;
			return true;
		}
		int chance = GetSkill(EQ::skills::SkillRiposte) + 100;
		chance += (chance * (aabonuses.RiposteChance + spellbonuses.RiposteChance + itembonuses.RiposteChance)) / 100;
		chance /= 50;
		chance += itembonuses.HeroicDEX / 25; // live has "heroic strickthrough" here to counter
		if (counter_riposte || counter_all) {
			float counter = (counter_riposte + counter_all) / 100.0f;
			chance -= chance * counter;
		}
		// AA Slippery Attacks
		if (hit.hand == EQ::invslot::slotSecondary) {
			int slip = aabonuses.OffhandRiposteFail + itembonuses.OffhandRiposteFail + spellbonuses.OffhandRiposteFail;
			chance += chance * slip / 100;
		}
		if (chance > 0 && zone->random.Roll(chance)) { // could be <0 from offhand stuff
			hit.damage_done = DMG_RIPOSTED;
			return true;
		}
	}
	*/

	if (IsClient() && spellbonuses.RiposteChance == 10000 && InFront)
	{
		CastToClient()->CheckIncreaseSkill(EQ::skills::SkillRiposte, other, -10);
		hit.damage_done = DMG_RIPOSTED;
		return true;
	}

	if (spellbonuses.DodgeChance == 10000 && InFront) {
		CastToClient()->CheckIncreaseSkill(EQ::skills::SkillDodge, other, -10);
		hit.damage_done = DMG_DODGED;
		return true;
	}



	if (hit.hand != EQ::invslot::slotRange && (CanThisClassRiposte() || IsEnraged()) && InFront && !ImmuneRipo) {
		if (IsClient() && CastToClient()->IsSitting()) {
			return false;
		}
		if (IsEnraged()) {
			hit.damage_done = DMG_RIPOSTED;
			Log(Logs::Detail, Logs::Combat, "I am enraged, riposting frontal attack.");
			return true;
		}
		if (IsClient())
			CastToClient()->CheckIncreaseSkill(EQ::skills::SkillRiposte, other, -10);
		// check auto discs ... I guess aa/items too :P
		int chance = GetSkill(EQ::skills::SkillRiposte) + 100;
		chance /= 100;

		if (chance > 0 && zone->random.Roll(chance)) { // could be <0 from offhand stuff
			hit.damage_done = DMG_RIPOSTED;
			return true;
		}
	}

	/* LATER ERA
	// block
	bool bBlockFromRear = false;

	// a successful roll on this does not mean a successful block is forthcoming. only that a chance to block
	// from a direction other than the rear is granted.

	int BlockBehindChance = aabonuses.BlockBehind + spellbonuses.BlockBehind + itembonuses.BlockBehind;

	if (BlockBehindChance && zone->random.Roll(BlockBehindChance))
		bBlockFromRear = true;

	if (CanThisClassBlock() && (InFront || bBlockFromRear)) {
		if (IsClient() && CastToClient()->IsSitting()) {
			return false;
		}
		if (IsClient())
			CastToClient()->CheckIncreaseSkill(EQ::skills::SkillBlock, other, -10);
		// check auto discs ... I guess aa/items too :P
		if (spellbonuses.IncreaseBlockChance == 10000 || aabonuses.IncreaseBlockChance == 10000 ||
			itembonuses.IncreaseBlockChance == 10000) {
			hit.damage_done = DMG_BLOCKED;
			return true;
		}
		int chance = GetSkill(EQ::skills::SkillBlock) + 100;
		chance += (chance * (aabonuses.IncreaseBlockChance + spellbonuses.IncreaseBlockChance + itembonuses.IncreaseBlockChance)) / 100;
		chance /= 25;
		chance += itembonuses.HeroicDEX / 25; // live has "heroic strickthrough" here to counter
		if (counter_block || counter_all) {
			float counter = (counter_block + counter_all) / 100.0f;
			chance -= chance * counter;
		}
		if (zone->random.Roll(chance)) {
			hit.damage_done = DMG_BLOCKED;
			return true;
		}
	}
	*/

	if (CanThisClassBlock() && InFront) {
		if (IsClient() && CastToClient()->IsSitting()) {
			return false;
		}
		if (IsClient())
			CastToClient()->CheckIncreaseSkill(EQ::skills::SkillBlock, other, -10);

		int chance = GetSkill(EQ::skills::SkillBlock) + 100;
		chance /= 50;
		if (zone->random.Roll(chance)) {
			hit.damage_done = DMG_BLOCKED;
			return true;
		}
	}

	/* LATER ERA
	// parry
	if (CanThisClassParry() && InFront && hit.hand != EQ::invslot::slotRange) {
		if (IsClient() && CastToClient()->IsSitting()) {
			return false;
		}
		if (IsClient())
			CastToClient()->CheckIncreaseSkill(EQ::skills::SkillParry, other, -10);
		// check auto discs ... I guess aa/items too :P
		if (spellbonuses.ParryChance == 10000 || aabonuses.ParryChance == 10000 || itembonuses.ParryChance == 10000) {
			hit.damage_done = DMG_PARRIED;
			return true;
		}
		int chance = GetSkill(EQ::skills::SkillParry) + 100;
		chance += (chance * (aabonuses.ParryChance + spellbonuses.ParryChance + itembonuses.ParryChance)) / 100;
		chance /= 45;
		chance += itembonuses.HeroicDEX / 25; // live has "heroic strickthrough" here to counter
		if (counter_parry || counter_all) {
			float counter = (counter_parry + counter_all) / 100.0f;
			chance -= chance * counter;
		}
		if (zone->random.Roll(chance)) {
			hit.damage_done = DMG_PARRIED;
			return true;
		}
	}
	*/

	// parry
	if (CanThisClassParry() && InFront && hit.hand != EQ::invslot::slotRange) {
		if (IsClient() && CastToClient()->IsSitting()) {
			return false;
		}
		if (IsClient())
			CastToClient()->CheckIncreaseSkill(EQ::skills::SkillParry, other, -10);
		
		if (spellbonuses.ParryChance == 10000 || aabonuses.ParryChance == 10000 || itembonuses.ParryChance == 10000) {
			hit.damage_done = DMG_PARRIED;
			return true;
		}
		
		int chance = GetSkill(EQ::skills::SkillParry) + 100;
		chance /= 75;

		if (zone->random.Roll(chance)) {
			hit.damage_done = DMG_PARRIED;
			return true;
		}
	}

	/* LATER ERA
	// dodge
	if (CanThisClassDodge() && (InFront || GetClass() == MONK)) {
		if (IsClient() && CastToClient()->IsSitting()) {
			return false;
		}
		if (IsClient())
			CastToClient()->CheckIncreaseSkill(EQ::skills::SkillDodge, other, -10);
		// check auto discs ... I guess aa/items too :P
		if (spellbonuses.DodgeChance == 10000 || aabonuses.DodgeChance == 10000 || itembonuses.DodgeChance == 10000) {
			hit.damage_done = DMG_DODGED;
			return true;
		}
		int chance = GetSkill(EQ::skills::SkillDodge) + 100;
		chance += (chance * (aabonuses.DodgeChance + spellbonuses.DodgeChance + itembonuses.DodgeChance)) / 100;
		chance /= 45;
		chance += itembonuses.HeroicAGI / 25; // live has "heroic strickthrough" here to counter
		if (counter_dodge || counter_all) {
			float counter = (counter_dodge + counter_all) / 100.0f;
			chance -= chance * counter;
		}
		if (zone->random.Roll(chance)) {
			hit.damage_done = DMG_DODGED;
			return true;
		}
	}
	*/

	// dodge
	if (CanThisClassDodge() && (InFront || GetClass() == MONK)) {
		if (IsClient() && CastToClient()->IsSitting()) {
			return false;
		}
		if (IsClient())
			CastToClient()->CheckIncreaseSkill(EQ::skills::SkillDodge, other, -10);

		int chance = GetSkill(EQ::skills::SkillDodge) + 100;
		chance /= 75;

		if (zone->random.Roll(chance)) {
			hit.damage_done = DMG_DODGED;
			return true;
		}
	}

	/* LATER ERA
	// Try Shield Block OR TwoHandBluntBlockCheck
	if (HasShieldEquiped() && (aabonuses.ShieldBlock || spellbonuses.ShieldBlock || itembonuses.ShieldBlock) && (InFront || bBlockFromRear)) {
		if (IsClient() && CastToClient()->IsSitting()) {
			return false;
		}
		int chance = aabonuses.ShieldBlock + spellbonuses.ShieldBlock + itembonuses.ShieldBlock;
		if (counter_block || counter_all) {
			float counter = (counter_block + counter_all) / 100.0f;
			chance -= chance * counter;
		}
		if (zone->random.Roll(chance)) {
			hit.damage_done = DMG_BLOCKED;
			return true;
		}
	}

	if (HasTwoHandBluntEquiped() && (aabonuses.TwoHandBluntBlock || spellbonuses.TwoHandBluntBlock || itembonuses.TwoHandBluntBlock) && (InFront || bBlockFromRear)) {
		if (IsClient() && CastToClient()->IsSitting()) {
			return false;
		}
		int chance = aabonuses.TwoHandBluntBlock + itembonuses.TwoHandBluntBlock + spellbonuses.TwoHandBluntBlock;
		if (counter_block || counter_all) {
			float counter = (counter_block + counter_all) / 100.0f;
			chance -= chance * counter;
		}
		if (zone->random.Roll(chance)) {
			hit.damage_done = DMG_BLOCKED;
			return true;
		}
	}
	*/

	return false;
}

int Mob::GetACSoftcap()
{
	// from test server Resources/ACMitigation.txt
	static int war_softcaps[] = {
		312, 314, 316, 318, 320, 322, 324, 326, 328, 330, 332, 334, 336, 338, 340, 342, 344, 346, 348, 350, 352,
		354, 356, 358, 360, 362, 364, 366, 368, 370, 372, 374, 376, 378, 380, 382, 384, 386, 388, 390, 392, 394,
		396, 398, 400, 402, 404, 406, 408, 410, 412, 414, 416, 418, 420, 422, 424, 426, 428, 430, 432, 434, 436,
		438, 440, 442, 444, 446, 448, 450, 452, 454, 456, 458, 460, 462, 464, 466, 468, 470, 472, 474, 476, 478,
		480, 482, 484, 486, 488, 490, 492, 494, 496, 498, 500, 502, 504, 506, 508, 510, 512, 514, 516, 518, 520
	};

	static int clrbrdmnk_softcaps[] = {
		274, 276, 278, 278, 280, 282, 284, 286, 288, 290, 292, 292, 294, 296, 298, 300, 302, 304, 306, 308, 308,
		310, 312, 314, 316, 318, 320, 322, 322, 324, 326, 328, 330, 332, 334, 336, 336, 338, 340, 342, 344, 346,
		348, 350, 352, 352, 354, 356, 358, 360, 362, 364, 366, 366, 368, 370, 372, 374, 376, 378, 380, 380, 382,
		384, 386, 388, 390, 392, 394, 396, 396, 398, 400, 402, 404, 406, 408, 410, 410, 412, 414, 416, 418, 420,
		422, 424, 424, 426, 428, 430, 432, 434, 436, 438, 440, 440, 442, 444, 446, 448, 450, 452, 454, 454, 456
	};

	static int palshd_softcaps[] = {
		298, 300, 302, 304, 306, 308, 310, 312, 314, 316, 318, 320, 322, 324, 326, 328, 330, 332, 334, 336, 336,
		338, 340, 342, 344, 346, 348, 350, 352, 354, 356, 358, 360, 362, 364, 366, 368, 370, 372, 374, 376, 378,
		380, 382, 384, 384, 386, 388, 390, 392, 394, 396, 398, 400, 402, 404, 406, 408, 410, 412, 414, 416, 418,
		420, 422, 424, 426, 428, 430, 432, 432, 434, 436, 438, 440, 442, 444, 446, 448, 450, 452, 454, 456, 458,
		460, 462, 464, 466, 468, 470, 472, 474, 476, 478, 480, 480, 482, 484, 486, 488, 490, 492, 494, 496, 498
	};

	static int rng_softcaps[] = {
		286, 288, 290, 292, 294, 296, 298, 298, 300, 302, 304, 306, 308, 310, 312, 314, 316, 318, 320, 322, 322,
		324, 326, 328, 330, 332, 334, 336, 338, 340, 342, 344, 344, 346, 348, 350, 352, 354, 356, 358, 360, 362,
		364, 366, 368, 368, 370, 372, 374, 376, 378, 380, 382, 384, 386, 388, 390, 390, 392, 394, 396, 398, 400,
		402, 404, 406, 408, 410, 412, 414, 414, 416, 418, 420, 422, 424, 426, 428, 430, 432, 434, 436, 436, 438,
		440, 442, 444, 446, 448, 450, 452, 454, 456, 458, 460, 460, 462, 464, 466, 468, 470, 472, 474, 476, 478
	};

	static int dru_softcaps[] = {
		254, 256, 258, 260, 262, 264, 264, 266, 268, 270, 272, 272, 274, 276, 278, 280, 282, 282, 284, 286, 288,
		290, 290, 292, 294, 296, 298, 300, 300, 302, 304, 306, 308, 308, 310, 312, 314, 316, 318, 318, 320, 322,
		324, 326, 328, 328, 330, 332, 334, 336, 336, 338, 340, 342, 344, 346, 346, 348, 350, 352, 354, 354, 356,
		358, 360, 362, 364, 364, 366, 368, 370, 372, 372, 374, 376, 378, 380, 382, 382, 384, 386, 388, 390, 390,
		392, 394, 396, 398, 400, 400, 402, 404, 406, 408, 410, 410, 412, 414, 416, 418, 418, 420, 422, 424, 426
	};

	static int rogshmbstber_softcaps[] = {
		264, 266, 268, 270, 272, 272, 274, 276, 278, 280, 282, 282, 284, 286, 288, 290, 292, 294, 294, 296, 298,
		300, 302, 304, 306, 306, 308, 310, 312, 314, 316, 316, 318, 320, 322, 324, 326, 328, 328, 330, 332, 334,
		336, 338, 340, 340, 342, 344, 346, 348, 350, 350, 352, 354, 356, 358, 360, 362, 362, 364, 366, 368, 370,
		372, 374, 374, 376, 378, 380, 382, 384, 384, 386, 388, 390, 392, 394, 396, 396, 398, 400, 402, 404, 406,
		408, 408, 410, 412, 414, 416, 418, 418, 420, 422, 424, 426, 428, 430, 430, 432, 434, 436, 438, 440, 442
	};

	static int necwizmagenc_softcaps[] = {
		248, 250, 252, 254, 256, 256, 258, 260, 262, 264, 264, 266, 268, 270, 272, 272, 274, 276, 278, 280, 280,
		282, 284, 286, 288, 288, 290, 292, 294, 296, 296, 298, 300, 302, 304, 304, 306, 308, 310, 312, 312, 314,
		316, 318, 320, 320, 322, 324, 326, 328, 328, 330, 332, 334, 336, 336, 338, 340, 342, 344, 344, 346, 348,
		350, 352, 352, 354, 356, 358, 360, 360, 362, 364, 366, 368, 368, 370, 372, 374, 376, 376, 378, 380, 382,
		384, 384, 386, 388, 390, 392, 392, 394, 396, 398, 400, 400, 402, 404, 406, 408, 408, 410, 412, 414, 416
	};

	int level = std::min(105, static_cast<int>(GetLevel())) - 1;

	switch (GetClass()) {
	case WARRIOR:
		return war_softcaps[level];
	case CLERIC:
	case BARD:
	case MONK:
		return clrbrdmnk_softcaps[level];
	case PALADIN:
	case SHADOWKNIGHT:
		return palshd_softcaps[level];
	case RANGER:
		return rng_softcaps[level];
	case DRUID:
		return dru_softcaps[level];
	case ROGUE:
	case SHAMAN:
	case BEASTLORD:
	case BERSERKER:
		return rogshmbstber_softcaps[level];
	case NECROMANCER:
	case WIZARD:
	case MAGICIAN:
	case ENCHANTER:
		return necwizmagenc_softcaps[level];
	default:
		return 350;
	}
}

double Mob::GetSoftcapReturns()
{
	// These are based on the dev post, they seem to be correct for every level
	// AKA no more hard caps
	switch (GetClass()) {
	case WARRIOR:
		return 0.35;
	case CLERIC:
	case BARD:
	case MONK:
		return 0.3;
	case PALADIN:
	case SHADOWKNIGHT:
		return 0.33;
	case RANGER:
		return 0.315;
	case DRUID:
		return 0.265;
	case ROGUE:
	case SHAMAN:
	case BEASTLORD:
	case BERSERKER:
		return 0.28;
	case NECROMANCER:
	case WIZARD:
	case MAGICIAN:
	case ENCHANTER:
		return 0.25;
	default:
		return 0.3;
	}
}

int Mob::GetClassRaceACBonus()
{
	int ac_bonus = 0;
	auto level = GetLevel();
	if (GetClass() == MONK) {
		int hardcap = 30;
		int softcap = 14;
		if (level > 99) {
			hardcap = 58;
			softcap = 35;
		}
		else if (level > 94) {
			hardcap = 57;
			softcap = 34;
		}
		else if (level > 89) {
			hardcap = 56;
			softcap = 33;
		}
		else if (level > 84) {
			hardcap = 55;
			softcap = 32;
		}
		else if (level > 79) {
			hardcap = 54;
			softcap = 31;
		}
		else if (level > 74) {
			hardcap = 53;
			softcap = 30;
		}
		else if (level > 69) {
			hardcap = 53;
			softcap = 28;
		}
		else if (level > 64) {
			hardcap = 53;
			softcap = 26;
		}
		else if (level > 63) {
			hardcap = 50;
			softcap = 24;
		}
		else if (level > 61) {
			hardcap = 47;
			softcap = 24;
		}
		else if (level > 59) {
			hardcap = 45;
			softcap = 24;
		}
		else if (level > 54) {
			hardcap = 40;
			softcap = 20;
		}
		else if (level > 50) {
			hardcap = 38;
			softcap = 18;
		}
		else if (level > 44) {
			hardcap = 36;
			softcap = 17;
		}
		else if (level > 29) {
			hardcap = 34;
			softcap = 16;
		}
		else if (level > 14) {
			hardcap = 32;
			softcap = 15;
		}
		int weight = IsClient() ? CastToClient()->CalcCurrentWeight()/10 : 0;
		if (weight < hardcap - 1) {
			double temp = level + 5;
			if (weight > softcap) {
				double redux = static_cast<double>(weight - softcap) * 6.66667;
				redux = (100.0 - std::min(100.0, redux)) * 0.01;
				temp = std::max(0.0, temp * redux);
			}
			ac_bonus = static_cast<int>((4.0 * temp) / 3.0);
		}
		else if (weight > hardcap + 1) {
			double temp = level + 5;
			double multiplier = std::min(1.0, (weight - (static_cast<double>(hardcap) - 10.0)) / 100.0);
			temp = (4.0 * temp) / 3.0;
			ac_bonus -= static_cast<int>(temp * multiplier);
		}
	}

	if (GetClass() == ROGUE) {
		int level_scaler = level - 26;
		if (GetAGI() < 80)
			ac_bonus = level_scaler / 4;
		else if (GetAGI() < 85)
			ac_bonus = (level_scaler * 2) / 4;
		else if (GetAGI() < 90)
			ac_bonus = (level_scaler * 3) / 4;
		else if (GetAGI() < 100)
			ac_bonus = (level_scaler * 4) / 4;
		else if (GetAGI() >= 100)
			ac_bonus = (level_scaler * 5) / 4;
		if (ac_bonus > 12)
			ac_bonus = 12;
	}

	if (GetClass() == BEASTLORD) {
		int level_scaler = level - 6;
		if (GetAGI() < 80)
			ac_bonus = level_scaler / 5;
		else if (GetAGI() < 85)
			ac_bonus = (level_scaler * 2) / 5;
		else if (GetAGI() < 90)
			ac_bonus = (level_scaler * 3) / 5;
		else if (GetAGI() < 100)
			ac_bonus = (level_scaler * 4) / 5;
		else if (GetAGI() >= 100)
			ac_bonus = (level_scaler * 5) / 5;
		if (ac_bonus > 16)
			ac_bonus = 16;
	}

	if (GetRace() == IKSAR)
		ac_bonus += EQ::Clamp(static_cast<int>(level), 10, 35);

	return ac_bonus;
}

int Mob::ACSum()
{
	int ac = 0; // this should be base AC whenever shrouds come around
	ac += itembonuses.AC; // items + food + tribute
	int shield_ac = 0;
	if (HasShieldEquiped() && IsClient()) {
		auto client = CastToClient();
		auto inst = client->GetInv().GetItem(EQ::invslot::slotSecondary);
		if (inst) {
			if (inst->GetItemRecommendedLevel(true) <= GetLevel())
				shield_ac = inst->GetItemArmorClass(true);
			else
				shield_ac = client->CalcRecommendedLevelBonus(GetLevel(), inst->GetItemRecommendedLevel(true), inst->GetItemArmorClass(true));
		}
		shield_ac += client->GetHeroicSTR() / 10;
	}
	// EQ math
	ac = (ac * 4) / 3;
	// anti-twink
	if (IsClient() && GetLevel() < RuleI(Combat, LevelToStopACTwinkControl))
		ac = std::min(ac, 25 + 6 * GetLevel());
	ac = std::max(0, ac + GetClassRaceACBonus());
	if (IsNPC()) {
		// This is the developer tweaked number
		// for the VAST amount of NPCs in EQ this number didn't exceed 600 until recently (PoWar)
		// According to the guild hall Combat Dummies, a level 50 classic EQ mob it should be ~115
		// For a 60 PoP mob ~120, 70 OoW ~120
		ac += GetAC();
		Mob *owner = nullptr;
		if (IsPet())
			owner = GetOwner();
		else if (CastToNPC()->GetSwarmOwner())
			owner = entity_list.GetMobID(CastToNPC()->GetSwarmOwner());
		if (owner)
			ac += owner->aabonuses.PetAvoidance + owner->spellbonuses.PetAvoidance + owner->itembonuses.PetAvoidance;
		auto spell_aa_ac = aabonuses.AC + spellbonuses.AC;
		ac += GetSkill(EQ::skills::SkillDefense) / 5;
		if (EQ::ValueWithin(static_cast<int>(GetClass()), NECROMANCER, ENCHANTER))
			ac += spell_aa_ac / 3;
		else
			ac += spell_aa_ac / 4;
	}
	else { // TODO: so we can't set NPC skills ... so the skill bonus ends up being HUGE so lets nerf them a bit
		auto spell_aa_ac = aabonuses.AC + spellbonuses.AC;
		if (EQ::ValueWithin(static_cast<int>(GetClass()), NECROMANCER, ENCHANTER))
			ac += GetSkill(EQ::skills::SkillDefense) / 2 + spell_aa_ac / 3;
		else
			ac += GetSkill(EQ::skills::SkillDefense) / 3 + spell_aa_ac / 4;
	}

	if (GetAGI() > 70)
		ac += GetAGI() / 20;
	if (ac < 0)
		ac = 0;

	if (IsClient()
#ifdef BOTS
		|| IsBot()
#endif
		) {
		auto softcap = GetACSoftcap();
		auto returns = GetSoftcapReturns();
		int total_aclimitmod = aabonuses.CombatStability + itembonuses.CombatStability + spellbonuses.CombatStability;
		if (total_aclimitmod)
			softcap = (softcap * (100 + total_aclimitmod)) / 100;
		softcap += shield_ac;
		if (ac > softcap) {
			auto over_cap = ac - softcap;
			ac = softcap + (over_cap * returns);
		}
		LogCombatDetail("ACSum ac [{}] softcap [{}] returns [{}]", ac, softcap, returns);
	}
	else {
		LogCombatDetail("ACSum ac [{}]", ac);
	}

	return ac;
}

int Mob::GetBestMeleeSkill()
{
	int bestSkill = 0;
	EQ::skills::SkillType meleeSkills[] =
	{ EQ::skills::Skill1HBlunt,
		EQ::skills::Skill1HSlashing,
		EQ::skills::Skill2HBlunt,
		EQ::skills::Skill2HSlashing,
		EQ::skills::SkillHandtoHand,
		EQ::skills::Skill1HPiercing,
		EQ::skills::Skill2HPiercing,
		EQ::skills::SkillCount
	};
	int i;

	for (i = 0; meleeSkills[i] != EQ::skills::SkillCount; ++i) {
		int value;
		value = GetSkill(meleeSkills[i]);
		bestSkill = std::max(value, bestSkill);
	}

	return bestSkill;
}

int Mob::offense(EQ::skills::SkillType skill)
{
	int offense = GetSkill(skill);
	int stat_bonus = GetSTR();

	switch (skill) {
	case EQ::skills::SkillArchery:
	case EQ::skills::SkillThrowing:
		stat_bonus = GetDEX();
		break;

	// Mobs with no weapons default to H2H.
	// Since H2H is capped at 100 for many many classes,
	// lets not handicap mobs based on not spawning with a
	// weapon.
	//
	// Maybe we tweak this if Disarm is actually implemented.
	case EQ::skills::SkillHandtoHand:
		offense = GetBestMeleeSkill();
		break;
	}

	if (stat_bonus >= 75)
		offense += (2 * stat_bonus - 150) / 3;

	offense += GetATK();
	return offense;
}

double Mob::RollD20(int offense, int mitigation)
{
	static double mods[] = {
		0.1, 0.2, 0.3, 0.4, 0.5,
		0.6, 0.7, 0.8, 0.9, 1.0,
		1.1, 1.2, 1.3, 1.4, 1.5,
		1.6, 1.7, 1.8, 1.9, 2.0
	};

	if (IsClient() && CastToClient()->IsSitting())
		return mods[19];

	auto atk_roll = zone->random.Roll0(offense + 5);
	auto def_roll = zone->random.Roll0(mitigation + 5);

	int avg = (offense + mitigation + 10) / 2;
	int index = std::max(0, (atk_roll - def_roll) + (avg / 2));

	index = EQ::Clamp((index * 20) / avg, 0, 19);

	return mods[index];
}

void Mob::MeleeMitigation(Mob *attacker, DamageHitInfo &hit, ExtraAttackOptions *opts)
{
#ifdef LUA_EQEMU
	bool ignoreDefault = false;
	LuaParser::Instance()->MeleeMitigation(this, attacker, hit, opts, ignoreDefault);

	if (ignoreDefault) {
		return;
	}
#endif

	if (hit.damage_done < 0 || hit.base_damage == 0)
		return;

	Mob* defender = this;

	auto mitigation = defender->GetMitigationAC();
	if(defender->IsNPC())
		mitigation = defender->GetAC() * RuleR(Combat, NPCACMultiplier);
	if(defender->IsClient())
	{
		mitigation = defender->CastToClient()->GetRawItemAC();
		mitigation *= RuleR(Combat, ClientACMultiplier);
		if(attacker->IsNPC() && !(attacker->IsPet() && attacker->GetOwner()->IsClient()))
			mitigation += RuleI(Combat, ClientPVEACBoost);
	}
	//	if (IsClient() && attacker->IsClient())
	//		mitigation = mitigation * 80 / 100; // 2004 PvP changes

	//	if(defender->IsNPC() && attacker->IsClient()) {
	//		mitigation = mitigation * 75 / 100;
	//	}

	if (opts) {
		mitigation *= (1.0f - opts->armor_pen_percent);
		mitigation -= opts->armor_pen_flat;
	}

	auto roll = RollD20(hit.offense, mitigation);
	if (defender->IsNPC() && (attacker->IsClient() || attacker->IsPet())) {
		roll = std::max(0.9, roll);
	}
	if (IsClient() && CastToClient()->IsSitting()) {
		roll = 2;
	}
	// +0.5 for rounding, min to 1 dmg
	// Str bonus
	double str_bonus_damage = (((attacker->GetSTR() <= 255 ? attacker->GetSTR() : 255) / 25) * (attacker->GetLevel() / 60));
	str_bonus_damage = 0;
	if (attacker->IsClient()) {
		hit.damage_done = std::max(static_cast<int>(roll * static_cast<double>(hit.base_damage) + 0.5 + str_bonus_damage), 1);
	}
	else {
		hit.damage_done = std::max(static_cast<int>(roll * static_cast<double>(hit.base_damage) + 0.5), 1);
	}
	Log(Logs::Detail, Logs::Attack, "mitigation %d vs offense %d. base %d rolled %f str bonus %f damage %d", mitigation, hit.offense, hit.base_damage, roll, str_bonus_damage, hit.damage_done);
}

//Returns the weapon damage against the input mob
//if we cannot hit the mob with the current weapon we will get a value less than or equal to zero
//Else we know we can hit.
//GetWeaponDamage(mob*, const EQ::ItemData*) is intended to be used for mobs or any other situation where we do not have a client inventory item
//GetWeaponDamage(mob*, const EQ::ItemInstance*) is intended to be used for situations where we have a client inventory item
int Mob::GetWeaponDamage(Mob *against, const EQ::ItemData *weapon_item) {
	int dmg = 0;
	int banedmg = 0;

	//can't hit invulnerable stuff with weapons.
	if (against->GetInvul() || against->GetSpecialAbility(IMMUNE_MELEE)) {
		return 0;
	}

	//check to see if our weapons or fists are magical.
	if (against->GetSpecialAbility(IMMUNE_MELEE_NONMAGICAL)) {
		if (weapon_item) {
			if (weapon_item->Magic || against->IsCharmed()) {
				dmg = weapon_item->Damage;

				//this is more for non weapon items, ex: boots for kick
				//they don't have a dmg but we should be able to hit magical
				dmg = dmg <= 0 ? 1 : dmg;
			}
			else
				return 0;
		}
		else {
			if ((GetClass() == MONK || GetClass() == BEASTLORD) && GetLevel() >= 30) {
				dmg = GetHandToHandDamage();
			}
			else if (GetOwner() && GetLevel() >= RuleI(Combat, PetAttackMagicLevel)) {
				//pets wouldn't actually use this but...
				//it gives us an idea if we can hit due to the dual nature of this function
				dmg = 1;
			}
			else if (GetSpecialAbility(SPECATK_MAGICAL))
			{
				dmg = 1;
			}
			else if (against->IsCharmed())
			{
				dmg = 1;
			}
			else
				return 0;
		}
	}
	else {
		if (weapon_item) {
			dmg = weapon_item->Damage;

			dmg = dmg <= 0 ? 1 : dmg;
		}
		else {
			dmg = GetHandToHandDamage();
		}
	}

	int eledmg = 0;
	if (!against->GetSpecialAbility(IMMUNE_MAGIC)) {
		if (weapon_item && weapon_item->ElemDmgAmt) {
			//we don't check resist for npcs here
			eledmg = weapon_item->ElemDmgAmt;
			dmg += eledmg;
		}
	}

	if (against->GetSpecialAbility(IMMUNE_MELEE_EXCEPT_BANE)) {
		if (weapon_item) {
			if (weapon_item->BaneDmgBody == against->GetBodyType()) {
				banedmg += weapon_item->BaneDmgAmt;
			}

			if (weapon_item->BaneDmgRace == against->GetRace()) {
				banedmg += weapon_item->BaneDmgRaceAmt;
			}
		}

		if (!banedmg) {
			if (!GetSpecialAbility(SPECATK_BANE))
				return 0;
			else
				return 1;
		}
		else
			dmg += banedmg;
	}
	else {
		if (weapon_item) {
			if (weapon_item->BaneDmgBody == against->GetBodyType()) {
				banedmg += weapon_item->BaneDmgAmt;
			}

			if (weapon_item->BaneDmgRace == against->GetRace()) {
				banedmg += weapon_item->BaneDmgRaceAmt;
			}
		}

		dmg += (banedmg + eledmg);
	}

	if (dmg <= 0) {
		return 0;
	}
	else
		return dmg;
}

int Mob::GetWeaponDamage(Mob *against, const EQ::ItemInstance *weapon_item, uint32 *hate)
{
	int dmg = 0;
	int banedmg = 0;
	int x = 0;

	if (!against || against->GetInvul() || against->GetSpecialAbility(IMMUNE_MELEE))
		return 0;

	// check for items being illegally attained
	if (weapon_item) {
		if (!weapon_item->GetItem())
			return 0;

		if (weapon_item->GetItemRequiredLevel(true) > GetLevel())
			return 0;

		if (!weapon_item->IsEquipable(GetBaseRace(), GetClass()))
			return 0;
	}

	if (against->GetSpecialAbility(IMMUNE_MELEE_NONMAGICAL)) {
		if (weapon_item) {
			// check to see if the weapon is magic
			bool MagicWeapon = weapon_item->GetItemMagical(true) || spellbonuses.MagicWeapon || itembonuses.MagicWeapon;
			if (MagicWeapon) {
				auto rec_level = weapon_item->GetItemRecommendedLevel(true);
				if (IsClient() && GetLevel() < rec_level)
					dmg = CastToClient()->CalcRecommendedLevelBonus(
						GetLevel(), rec_level, weapon_item->GetItemWeaponDamage(true));
				else
					dmg = weapon_item->GetItemWeaponDamage(true);
				dmg = dmg <= 0 ? 1 : dmg;
			}
			else {
				return 0;
			}
		}
		else {
			bool MagicGloves = false;
			if (IsClient()) {
				const EQ::ItemInstance *gloves = CastToClient()->GetInv().GetItem(EQ::invslot::slotHands);
				if (gloves)
					MagicGloves = gloves->GetItemMagical(true);
			}

			if (GetClass() == MONK || GetClass() == BEASTLORD) {
				if (MagicGloves || GetLevel() >= 30) {
					dmg = GetHandToHandDamage();
					if (hate)
						*hate += dmg;
				}
			}
			else if (GetOwner() &&
				GetLevel() >=
				RuleI(Combat, PetAttackMagicLevel)) { // pets wouldn't actually use this but...
				dmg = 1; // it gives us an idea if we can hit
			}
			else if (MagicGloves || GetSpecialAbility(SPECATK_MAGICAL)) {
				dmg = 1;
			}
			else
				return 0;
		}
	}
	else {
		if (weapon_item) {
			if (weapon_item->GetItem()) {
				auto rec_level = weapon_item->GetItemRecommendedLevel(true);
				if (IsClient() && GetLevel() < rec_level) {
					dmg = CastToClient()->CalcRecommendedLevelBonus(
						GetLevel(), rec_level, weapon_item->GetItemWeaponDamage(true));
				}
				else {
					dmg = weapon_item->GetItemWeaponDamage(true);
				}

				dmg = dmg <= 0 ? 1 : dmg;
			}
		}
		else {
			dmg = GetHandToHandDamage();
			if (hate)
				*hate += dmg;
		}
	}

	int eledmg = 0;
	if (!against->GetSpecialAbility(IMMUNE_MAGIC)) {
		if (weapon_item && weapon_item->GetItem() && weapon_item->GetItemElementalFlag(true))
			// the client actually has the way this is done, it does not appear to check req!
			eledmg = against->ResistElementalWeaponDmg(weapon_item);
	}

	if (weapon_item && weapon_item->GetItem() &&
		(weapon_item->GetItemBaneDamageBody(true) || weapon_item->GetItemBaneDamageRace(true)))
		banedmg = against->CheckBaneDamage(weapon_item);

	if (against->GetSpecialAbility(IMMUNE_MELEE_EXCEPT_BANE)) {
		if (!banedmg) {
			if (!GetSpecialAbility(SPECATK_BANE))
				return 0;
			else
				return 1;
		}
		else {
			dmg += (banedmg + eledmg);
			if (hate)
				*hate += banedmg;
		}
	}
	else {
		dmg += (banedmg + eledmg);
		if (hate)
			*hate += banedmg;
	}

	return std::max(0, dmg);
}

int Client::DoDamageCaps(int base_damage)
{
	// this is based on a client function that caps melee base_damage
	auto level = GetLevel();
	auto stop_level = RuleI(Combat, LevelToStopDamageCaps);
	if (stop_level && stop_level <= level)
		return base_damage;
	int cap = 0;
	if (level >= 125) {
		cap = 7 * level;
	}
	else if (level >= 110) {
		cap = 6 * level;
	}
	else if (level >= 90) {
		cap = 5 * level;
	}
	else if (level >= 70) {
		cap = 4 * level;
	}
	else if (level >= 40) {
		switch (GetClass()) {
		case CLERIC:
		case DRUID:
		case SHAMAN:
			cap = 80;
			break;
		case NECROMANCER:
		case WIZARD:
		case MAGICIAN:
		case ENCHANTER:
			cap = 40;
			break;
		default:
			cap = 200;
			break;
		}
	}
	else if (level >= 30) {
		switch (GetClass()) {
		case CLERIC:
		case DRUID:
		case SHAMAN:
			cap = 26;
			break;
		case NECROMANCER:
		case WIZARD:
		case MAGICIAN:
		case ENCHANTER:
			cap = 18;
			break;
		default:
			cap = 60;
			break;
		}
	}
	else if (level >= 20) {
		switch (GetClass()) {
		case CLERIC:
		case DRUID:
		case SHAMAN:
			cap = 20;
			break;
		case NECROMANCER:
		case WIZARD:
		case MAGICIAN:
		case ENCHANTER:
			cap = 12;
			break;
		default:
			cap = 30;
			break;
		}
	}
	else if (level >= 10) {
		switch (GetClass()) {
		case CLERIC:
		case DRUID:
		case SHAMAN:
			cap = 12;
			break;
		case NECROMANCER:
		case WIZARD:
		case MAGICIAN:
		case ENCHANTER:
			cap = 10;
			break;
		default:
			cap = 14;
			break;
		}
	}
	else {
		switch (GetClass()) {
		case CLERIC:
		case DRUID:
		case SHAMAN:
			cap = 9;
			break;
		case NECROMANCER:
		case WIZARD:
		case MAGICIAN:
		case ENCHANTER:
			cap = 6;
			break;
		default:
			cap = 10; // this is where the 20 damage cap comes from
			break;
		}
	}

	return std::min(cap, base_damage);
}

// other is the defender, this is the attacker
void Mob::DoAttack(Mob *other, DamageHitInfo &hit, ExtraAttackOptions *opts)
{
	if (!other)
		return;
	LogCombat("[{}]::DoAttack vs [{}] base [{}] min [{}] offense [{}] tohit [{}] skill [{}]", GetName(),
		other->GetName(), hit.base_damage, hit.min_damage, hit.offense, hit.tohit, hit.skill);

	// check to see if we hit..
	if (other->AvoidDamage(this, hit)) {
		int strike_through = itembonuses.StrikeThrough + spellbonuses.StrikeThrough + aabonuses.StrikeThrough;
		if (strike_through && zone->random.Roll(strike_through)) {
			MessageString(Chat::StrikeThrough,
				STRIKETHROUGH_STRING); // You strike through your opponents defenses!
			hit.damage_done = 1;			// set to one, we will check this to continue
		}
		// I'm pretty sure you can riposte a riposte
		if (hit.damage_done == DMG_RIPOSTED) {
			DoRiposte(other);
			//if (IsDead())
			return;
		}
		LogCombat("Avoided/strikethrough damage with code [{}]", hit.damage_done);
	}

	if (hit.damage_done >= 0) {
		if (other->CheckHitChance(this, hit)) {
			if (IsNPC() && other->IsClient() && other->animation > 0 && GetLevel() >= 5 && BehindMob(other, GetX(), GetY())) {
				// ~ 12% chance
				if (zone->random.Roll(12)) {
					int stun_resist2 = other->spellbonuses.FrontalStunResist + other->itembonuses.FrontalStunResist + other->aabonuses.FrontalStunResist;
					int stun_resist = other->spellbonuses.StunResist + other->itembonuses.StunResist + other->aabonuses.StunResist;
					if (zone->random.Roll(stun_resist2)) {
						other->MessageString(Chat::Stun, AVOID_STUNNING_BLOW);
					} else if (zone->random.Roll(stun_resist)) {
						other->MessageString(Chat::Stun, SHAKE_OFF_STUN);
					} else {
						// other->Stun(3000); // yuck -- 3 seconds
					}
				}
			}
			other->MeleeMitigation(this, hit, opts);
			if (hit.damage_done > 0) {
				ApplyDamageTable(hit);
				CommonOutgoingHitSuccess(other, hit, opts);
			}
			LogCombat("Final damage after all reductions: [{}]", hit.damage_done);
		}
		else {
			LogCombat("Attack missed. Damage set to 0");
			hit.damage_done = 0;
		}
	}
}

//used by complete heal and #heal
void Mob::Heal()
{
	SetMaxHP();
	SendHPUpdate();
}

void Client::SetPointTime()
{
		auto now = std::chrono::high_resolution_clock::now();
		m_pp.pvp2 = static_cast<uint32>(std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count());
		LogCombat("Epoch in s: [{}]", m_pp.pvp2);
		Save();
}

void Client::Damage(Mob* other, int32 damage, uint16 spell_id, EQ::skills::SkillType attack_skill, bool avoidable, int8 buffslot, bool iBuffTic, eSpecialAttacks special)
{
	if (dead || IsCorpse())
		return;

	if (spell_id == 0)
		spell_id = SPELL_UNKNOWN;

	int PvPMitigation = RuleI(World, PVPMeleeMitigation);
	// Blasting ourselfs is considered PvP
	//Don't do PvP mitigation if the caster is damaging himself
	//should this be applied to all damage? comments sound like some is for spell DMG
	//patch notes on PVP reductions only mention archery/throwing ... not normal dmg
	if (other && other->IsClient() && (other != this) && damage > 0) {
		if (attack_skill == EQ::skills::SkillAbjuration ||  //spells
			attack_skill == EQ::skills::SkillAlteration ||
			attack_skill == EQ::skills::SkillConjuration ||
			attack_skill == EQ::skills::SkillDivination ||
			(attack_skill == EQ::skills::SkillEvocation && spell_id != 2751) ||		// exclude manaburn
			spell_id == 2821 || spell_id == 88)
			if (iBuffTic)
				PvPMitigation = RuleI(World, PVPDoTMitigation);
			else
				PvPMitigation = RuleI(World, PVPSpellMitigation);
		if (attack_skill == EQ::skills::SkillArchery ||  //ranged
			attack_skill == EQ::skills::SkillThrowing) PvPMitigation = RuleI(World, PVPRangedMitigation);

	}

	if (other && (other->IsClient() || other->GetUltimateOwner()->IsClient()) && (other != this) && damage > 0) {
		PCYellForHelp(this, other);
	}

	if (damage > 0) {
		if (attack_skill == EQ::skills::SkillKick ||  //slam/bash/kick
			attack_skill == EQ::skills::SkillBash) {
			PvPMitigation = 50;
			damage += 2;
		}
	}

	/*
	if (!ClientFinishedLoading())
		damage = -5;
	*/

	damage = std::min(damage * PvPMitigation / 100, damage);
	
	if (other && IsClient() && damage > 0) {
		//this->CastToClient()->Accumulate(other->GetCleanName(), damage);
		zone->m_pvpstatinterface->Damage(other->GetCleanName(), GetCleanName(), damage, attack_skill);
		if (damage > GetHP())
		{
			zone->m_pvpstatinterface->LastHit(other->GetCleanName(), GetCleanName(), damage);
			zone->m_pvpstatinterface->OverDamage(other->GetCleanName(), GetCleanName(), damage - GetHP());
		}
	}

	//do a majority of the work...
	CommonDamage(other, damage, spell_id, attack_skill, avoidable, buffslot, iBuffTic, special);
	SendHPUpdate();



	if (damage > 0) {

		if (spell_id == SPELL_UNKNOWN)
			CheckIncreaseSkill(EQ::skills::SkillDefense, other, -12);
	}
}

bool Client::Death(Mob* killerMob, int32 damage, uint16 spell, EQ::skills::SkillType attack_skill)
{
	//Log(Logs::Detail, Logs::Combat, "Begin death by %s with %d damage, spell %d, skill %d", killerMob ? killerMob->GetName() : "Unknown", damage, spell, attack_skill);

	std::string query;
	std::string guild_dead;

	/*
	if (!ClientFinishedLoading())
		return false;
	*/

	if (!ClientFinishedLoading() || IsLD())
	{
		auto outapp = new EQApplicationPacket(OP_GMKick, 0);
		QueuePacket(outapp);
		Kick();

		auto pack = new ServerPacket(ServerOP_KickPlayer, sizeof(ServerKickPlayer_Struct));
		ServerKickPlayer_Struct* skp = (ServerKickPlayer_Struct*) pack->pBuffer;
		strcpy(skp->adminname, GetName());
		strcpy(skp->name, GetName());
		skp->adminrank = Admin();
		worldserver.SendPacket(pack);
		safe_delete(pack);
	}

	if (dead)
		return false;	//cant die more than once...

	if (!spell)
		spell = SPELL_UNKNOWN;

	if (GetPet() && GetPet()->Charmed()) {
		GetPet()->BuffFadeByEffect(SE_Charm);
	}

	char buffer[48] = { 0 };
	snprintf(buffer, 47, "%d %d %d %d", killerMob ? killerMob->GetID() : 0, damage, spell, static_cast<int>(attack_skill));
	if (parse->EventPlayer(EVENT_DEATH, this, buffer, 0) != 0) {
		if (GetHP() < 0) {
			SetHP(0);
		}
		return false;
	}

	if (killerMob && killerMob->IsClient() && (spell != SPELL_UNKNOWN) && damage > 0) {
		char val1[20] = { 0 };

		entity_list.MessageCloseString(
			this, /* Sender */
			false, /* Skip Sender */
			RuleI(Range, DamageMessages),
			Chat::NonMelee, /* 283 */
			HIT_NON_MELEE, /* %1 hit %2 for %3 points of non-melee damage. */
			killerMob->GetCleanName(), /* Message1 */
			GetCleanName(), /* Message2 */
			ConvertArray(damage, val1)/* Message3 */
		);
	}

	int exploss = 0;
	//Log(Logs::Detail, Logs::Combat, "Fatal blow dealt by %s with %d damage, spell %d, skill %d", killerMob ? killerMob->GetName() : "Unknown", damage, spell, attack_skill);

	bool matchdeath = false;

	if(zone->m_matchsystem->IsPlayerInMatch(std::string(GetName())))
	{
		matchdeath = true;
		m_matchdeath = true;
		zone->m_matchsystem->Death(std::string(GetName()), std::string(killerMob->GetName()));
	}

	rez_timer.Disable();
	LogCombat("Fatal blow dealt by [{}] with [{}] damage, spell [{}], skill [{}]", killerMob ? killerMob->GetName() : "Unknown", damage, spell, attack_skill);
	
	/*
	#1: Send death packet to everyone
	*/
	uint8 killed_level = GetLevel();

	SendLogoutPackets();

	/* Make self become corpse packet */
	EQApplicationPacket app2(OP_BecomeCorpse, sizeof(BecomeCorpse_Struct));
	BecomeCorpse_Struct* bc = (BecomeCorpse_Struct*)app2.pBuffer;
	bc->spawn_id = GetID();
	bc->x = GetX();
	bc->y = GetY();
	bc->z = GetZ();
	QueuePacket(&app2);

	/* Make Death Packet */
	EQApplicationPacket app(OP_Death, sizeof(Death_Struct));
	Death_Struct* d = (Death_Struct*)app.pBuffer;
	d->spawn_id = GetID();
	d->killer_id = killerMob ? killerMob->GetID() : 0;
	if (killerMob && killerMob->IsPet()) {
		d->killer_id = killerMob->GetOwner() ? killerMob->GetOwner()->GetID() : 0;
	}
	else {
		d->killer_id = killerMob ? killerMob->GetID() : 0;
	}
	d->corpseid = GetID();
	d->bindzoneid = m_pp.binds[0].zoneId;
	d->spell_id = spell == SPELL_UNKNOWN ? 0xffffffff : spell;
	d->attack_skill = spell != SPELL_UNKNOWN ? 0xe7 : attack_skill;
	d->damage = damage;
	app.priority = 6;
	entity_list.QueueClients(this, &app);

	/*
	#2: figure out things that affect the player dying and mark them dead
	*/

	InterruptSpell();
	SetPet(0);
	SetHorseId(0);
	dead = true;

	int sz = strlen(zone->GetLongName());
	auto zonelong = new char[sz * 2];
	database.DoEscapeString(zonelong, zone->GetLongName(), sz);

	if (GetMerc()) {
		GetMerc()->Suspend();
	}

	if (killerMob != nullptr)
	{
		if (killerMob->IsNPC()) {
			parse->EventNPC(EVENT_SLAY, killerMob->CastToNPC(), this, "", 0);

			mod_client_death_npc(killerMob);

			uint16 emoteid = killerMob->GetEmoteID();
			if (emoteid != 0)
				killerMob->CastToNPC()->DoNPCEmote(KILLEDPC, emoteid, killerMob);
			killerMob->TrySpellOnKill(killed_level, spell);
		}

		if (killerMob->IsClient() && (IsDueling() || killerMob->CastToClient()->IsDueling())) {
			SetDueling(false);
			SetDuelTarget(0);
			if (killerMob->IsClient() && killerMob->CastToClient()->IsDueling() && killerMob->CastToClient()->GetDuelTarget() == GetID())
			{
				//if duel opponent killed us...
				killerMob->CastToClient()->SetDueling(false);
				killerMob->CastToClient()->SetDuelTarget(0);
				entity_list.DuelMessage(killerMob, this, false);

				mod_client_death_duel(killerMob);

			}
			else {
				//otherwise, we just died, end the duel.
				Mob* who = entity_list.GetMob(GetDuelTarget());
				if (who && who->IsClient()) {
					who->CastToClient()->SetDueling(false);
					who->CastToClient()->SetDuelTarget(0);
				}
			}
			//GetSwarmInfo()->GetOwner()
		}
		
		if (PVPDeath)
		{
			int zoneid = zone->GetZoneID();
			
			if (zone->GetLockout())
				database.SetLockout(CharacterID(), zone->GetZoneID());
			
			std::string guildname = database.GetGuildName(PVPKiller);
			guild_dead = guild_mgr.GetGuildName(this->GuildID());

			query = StringFormat("INSERT INTO wireint(_from, _to, message) VALUES ('%s', '%s', '%s <%s> has been killed by %s <%s> in %s!');",
				PVPKiller.c_str(), this->GetName(), this->GetName(), guild_mgr.GetGuildName(this->GuildID()), PVPKiller.c_str(),
				guildname.c_str(), zonelong);

      if(IsInAGuild())
			{
				worldserver.SendEmoteMessage(0, 0, 15, "[%s] A champion of <%s> has been slain!", zone->GetLongName(), guild_dead.c_str());
			}
			else
			{
				worldserver.SendEmoteMessage(0, 0, 15, "[%s] A champion has been slain!", zone->GetLongName());
			}
			
			database.QueryDatabase(query);
			
			//check IPs
			
			if ((GetIPString() != database.GetCharacterIP(PVPKiller)) || GetGM())
			{
				SetMana(0);

				if (abs(GetLevel() - ((int32)database.GetCharacterLevel(PVPKiller))) <= 4)
				{
					int killpoints = UpdateElo(killerMob, this);
					if(this->GetCanPoints())
					{
						killerMob->CastToClient()->AddOrSplitPVPPoints(killpoints, GetLevel());
						AddOrSplitPVPPoints(RuleI(Character, PVPDeathPoints), GetLevel());
						database.PVPKill(database.GetCharacterID(PVPKiller), PVPKiller, CharacterID(), std::string(GetCleanName()), zone->GetZoneID(), killpoints, RuleI(Character, PVPDeathPoints));
						SetPointTime();
					}
					SendPVPStats();
					killerMob->CastToClient()->SendPVPStats();
				}
			}
			else
			{
				SetMana(0);
				worldserver.SendEmoteMessage(0, 0, 15, "[%s] %s's offering of %s has been rejected.", zonelong, PVPKiller.c_str(), this->GetCleanName());
			}
			
			std::string ipfunc = GetIPString();
			std::string name (GetCleanName());
			std::string ipdb = database.GetCharacterIP(name);
			
			zone->m_pvpstatinterface->Kill(PVPKiller.c_str(), GetCleanName());
		}

		// else if(killerMob->IsClient() && killerMob != this || killerMob->IsPetOwnerClient() && (killerMob->IsPet() || killerMob->IsCharmed())) {
		else if ((killerMob->IsClient() && killerMob != this && !matchdeath) || ((killerMob->IsPet() && killerMob->GetOwner()->IsClient() && !matchdeath)) /*|| (killerMob->CastToNPC()->GetSwarmInfo() && killerMob->CastToNPC()->GetSwarmInfo()->GetOwner() && killerMob->CastToNPC()->GetSwarmInfo()->GetOwner()->IsClient())*/)
		{
			int zoneid = zone->GetZoneID();
			/*
				// Ak'Anon			Halas		Rivervale		NeriakA			NeriakB			NeriakC			KaladimA		KaladimB		Erudnext		Erudnint
			if (zoneid != 55 && zoneid != 29 && zoneid != 19 && zoneid != 40 && zoneid != 41 && zoneid != 42 && zoneid != 60 && zoneid != 67 && zoneid != 24 && zoneid != 23 &&
					// Paineel		Freporte		Freportn		Freportw		Gfaydark		Surefall		Qeynos		Qeynos2			Felwithea		Felwitheb
					zoneid != 75 && zoneid != 10 && zoneid != 9 && zoneid != 8 && zoneid != 54 && zoneid != 3 && zoneid != 1 && zoneid != 2 && zoneid != 61 && zoneid != 62 &&
					// Cabeast			Cabwest			Oggok			Grobb
					zoneid != 106 && zoneid != 82 && zoneid != 49 && zoneid != 52)
			*/
			/*
			//	SolB			Perma			Karnor's			Sebilis			Chardok			Charasis		Droga			Sky				Fear			Hate			Hole			VP					EJ				TD				DL				SF
			if (zoneid == 32 || zoneid == 73 || zoneid == 102 || zoneid == 89 || zoneid == 103 || zoneid == 105 || zoneid == 81 || zoneid == 71 || zoneid == 72 || zoneid == 76 || zoneid == 39 || zoneid == 108 || zoneid == 94 || zoneid == 96 || zoneid == 86 || zoneid == 91 || zoneid == 95)
				database.SetLockout(CharacterID(), zone->GetZoneID());
			*/
			
			if (zone->GetLockout())
				database.SetLockout(CharacterID(), zone->GetZoneID());

			if (killerMob->IsPet() && killerMob->GetOwner()->IsClient()) {
				zone->m_pvpstatinterface->Kill(killerMob->GetUltimateOwner()->GetCleanName(), GetCleanName());
				query = StringFormat("INSERT INTO wireint(_from, _to, message) VALUES ('%s', '%s', '%s <%s> has been killed by %s <%s> in %s!');",
					killerMob->GetOwner()->GetCleanName(), this->GetName(), this->GetName(), guild_mgr.GetGuildName(this->GuildID()), killerMob->GetOwner()->GetCleanName(),
					guild_mgr.GetGuildName(killerMob->GetOwner()->CastToClient()->GuildID()), zonelong);
					auto owner = GetUltimateOwner();
					if(owner && owner->IsClient() && owner->CastToClient()->GuildID() != GUILD_NONE)
					{
						guild_dead = guild_mgr.GetGuildName(owner->CastToClient()->GuildID());
					} else {
						guild_dead = "";
					}
        
				if(owner && owner->CastToClient()->IsInAGuild())
				{
					worldserver.SendEmoteMessage(0, 0, 15, "[%s] A champion of <%s> has been slain!", zone->GetLongName(), guild_dead.c_str());
				}
				else
				{
					worldserver.SendEmoteMessage(0, 0, 15, "[%s] A champion has been slain!", zone->GetLongName());
				}					
				//worldserver.SendEmoteMessage(0, 0, 15, "[%s] %s's <%s> blood has been offered to the gods by %s <%s>!", zone->GetLongName(), this->GetCleanName(),
					//guild_mgr.GetGuildName(this->GuildID()), killerMob->GetOwner()->GetCleanName(), guild_mgr.GetGuildName(killerMob->GetOwner()->CastToClient()->GuildID()));
				database.QueryDatabase(query);
				if ((killerMob->GetOwner()->CastToClient()->GetIP() != this->GetIP()) || GetGM()) {
					if (abs(GetLevel() - killerMob->GetOwner()->GetLevel()) <= 4)
					{
						if(this->GetCanPoints())
						{
							int killpoints = UpdateElo(killerMob->GetOwner(), this);
							killerMob->GetOwner()->CastToClient()->AddOrSplitPVPPoints(killpoints, GetLevel());
							AddOrSplitPVPPoints(RuleI(Character, PVPDeathPoints), GetLevel());
							database.PVPKill(killerMob->GetOwner()->CastToClient()->CharacterID(), std::string(killerMob->GetOwner()->GetCleanName()), CharacterID(), std::string(GetCleanName()), zone->GetZoneID(), killpoints, RuleI(Character, PVPDeathPoints));
							SetPointTime();
						}
						SendPVPStats();
						killerMob->GetOwner()->CastToClient()->SendPVPStats();
					}
				}
				else {
					SetMana(0);
					worldserver.SendEmoteMessage(0, 0, 15, "[%s] %s's offering of %s has been rejected.", zonelong, killerMob->GetOwner()->GetCleanName(), this->GetCleanName());
				}
			}
			else {
				zone->m_pvpstatinterface->Kill(killerMob->GetCleanName(), GetCleanName());
				query = StringFormat("INSERT INTO wireint(_from, _to, message) VALUES ('%s', '%s', '%s <%s> has been killed by %s <%s> in %s!');",
					killerMob->GetCleanName(), this->GetName(), this->GetName(), guild_mgr.GetGuildName(this->GuildID()), killerMob->GetCleanName(),
					guild_mgr.GetGuildName(killerMob->CastToClient()->GuildID()), zonelong);
				guild_dead = guild_mgr.GetGuildName(this->CastToClient()->GuildID());

				if(IsInAGuild())
				{
					worldserver.SendEmoteMessage(0, 0, 15, "[%s] A champion of <%s> has been slain!", zone->GetLongName(), guild_dead.c_str());
				}
				else
				{
					worldserver.SendEmoteMessage(0, 0, 15, "[%s] A champion has been slain!", zone->GetLongName());
				}	
				//worldserver.SendEmoteMessage(0, 0, 15, "[%s] %s's <%s> blood has been offered to the gods by %s <%s>!", zone->GetLongName(), this->GetCleanName(),
					//guild_mgr.GetGuildName(this->GuildID()), killerMob->GetCleanName(), guild_mgr.GetGuildName(killerMob->CastToClient()->GuildID()));
				database.QueryDatabase(query);
				if ((killerMob->CastToClient()->GetIP() != this->GetIP()) || GetGM()) {
					SetMana(0);

					if (abs(GetLevel() - killerMob->GetLevel()) <= 4)
					{
						if(this->GetCanPoints())
						{
							int killpoints = UpdateElo(killerMob, this);
							killerMob->CastToClient()->AddOrSplitPVPPoints(killpoints, GetLevel());
							AddOrSplitPVPPoints(RuleI(Character, PVPDeathPoints), GetLevel());
							database.PVPKill(killerMob->CastToClient()->CharacterID(), std::string(killerMob->GetCleanName()), CharacterID(), std::string(GetCleanName()), zone->GetZoneID(), killpoints, RuleI(Character, PVPDeathPoints));
							SetPointTime();
						}
						SendPVPStats();
						killerMob->CastToClient()->SendPVPStats();
					}
				}
				else {
					SetMana(0);
					worldserver.SendEmoteMessage(0, 0, 15, "[%s] %s's offering of %s has been rejected.", zone->GetLongName(), killerMob->GetCleanName(), this->GetCleanName());
				}
			}
		}
	}

	entity_list.RemoveFromTargets(this, true);
	hate_list.RemoveEntFromHateList(this);
	if (RuleB(Character, EnableXTargetting))
		RemoveAutoXTargets();

	//remove ourself from all proximities
	ClearAllProximities();

	/*
	#3: exp loss and corpse generation
	*/

	// figure out if they should lose exp
	if (RuleB(Character, UseDeathExpLossMult)) {
		float GetNum[] = { 0.005f,0.015f,0.025f,0.035f,0.045f,0.055f,0.065f,0.075f,0.085f,0.095f,0.110f };
		int Num = RuleI(Character, DeathExpLossMultiplier);
		if ((Num < 0) || (Num > 10))
			Num = 3;
		float loss = GetNum[Num];
		exploss = (int)((float)GetEXP() * (loss)); //loose % of total XP pending rule (choose 0-10)
	}

	if (!RuleB(Character, UseDeathExpLossMult)) {
		exploss = (int)(GetLevel() * (GetLevel() / 18.0) * 12000);
	}

	if (RuleB(Zone, LevelBasedEXPMods)) {
		// Death in levels with xp_mod (such as hell levels) was resulting
		// in losing more that appropriate since the loss was the same but
		// getting it back would take way longer.  This makes the death the
		// same amount of time to recover.  Will also lose more if level is
		// granting a bonus.
		exploss *= zone->level_exp_mod[GetLevel()].ExpMod;
	}

	if ((GetLevel() < RuleI(Character, DeathExpLossLevel)) || (GetLevel() > RuleI(Character, DeathExpLossMaxLevel)) || IsBecomeNPC())
	{
		exploss = 0;
	}
	else if (killerMob)
	{
		if (killerMob->IsClient())
		{
			int pvpleveldifference = 0;

			if (RuleI(World, PVPSettings) == 4)
				pvpleveldifference = 5; //Sullon Zek

			if (pvpleveldifference > 0) {
				int level_difference = 0;
				if (GetLevel() > killerMob->GetLevel())
					level_difference = GetLevel() - killerMob->GetLevel();
				else
					level_difference = killerMob->GetLevel() - GetLevel();

				if (level_difference > pvpleveldifference)
					exploss = 0;
			}
			else
			{
				exploss = 0;
			}
		}
		else if (killerMob->GetOwner() && killerMob->GetOwner()->IsClient())
		{
			exploss = 0;
		}
	}

	if (spell != SPELL_UNKNOWN)
	{
		uint32 buff_count = GetMaxTotalSlots();
		for (uint16 buffIt = 0; buffIt < buff_count; buffIt++)
		{
			if (buffs[buffIt].spellid == spell && buffs[buffIt].client)
			{
				exploss = 0;	// no exp loss for pvp dot
				break;
			}
		}
	}

	bool LeftCorpse = false;

	// now we apply the exp loss, unmem their spells, and make a corpse
	// unless they're a GM (or less than lvl 10
	if (!GetGM())
	{
		if (exploss > 0) {
			int32 newexp = GetEXP();
			if (exploss > newexp) {
				//lost more than we have... wtf..
				newexp = 1;
			}
			else {
				newexp -= exploss;
			}
			SetEXP(newexp, GetAAXP());
			//m_epp.perAA = 0;	//reset to no AA exp on death.
		}

		//this generates a lot of 'updates' to the client that the client does not need
		BuffFadeNonPersistDeath();
		if (RuleB(Character, UnmemSpellsOnDeath)) {
			if ((ClientVersionBit() & EQ::versions::maskSoFAndLater) && RuleB(Character, RespawnFromHover))
				UnmemSpellAll(true);
			else
				UnmemSpellAll(false);
		}

		if ((RuleB(Character, LeaveCorpses) && GetLevel() >= RuleI(Character, DeathItemLossLevel)) || RuleB(Character, LeaveNakedCorpses))
		{
			// creating the corpse takes the cash/items off the player too
			auto new_corpse = new Corpse(this, exploss);

			std::string tmp;
			database.GetVariable("ServerType", tmp);
			if (tmp[0] == '1' && tmp[1] == '\0' && killerMob != nullptr && (killerMob->IsClient() || (killerMob->IsPet() && killerMob->GetUltimateOwner()->IsClient())) && (killerMob != this || PVPDeath)) {
				database.GetVariable("PvPreward", tmp);
				int reward = atoi(tmp.c_str());
				if (reward == 3) {
					database.GetVariable("PvPitem", tmp);
					int pvpitem = atoi(tmp.c_str());
					if (pvpitem>0 && pvpitem<200000)
						new_corpse->SetPlayerKillItemID(pvpitem);
				}
				else if (reward == 2)
					new_corpse->SetPlayerKillItemID(-1);
				else if (reward == 1)
					new_corpse->SetPlayerKillItemID(1);
				else
					new_corpse->SetPlayerKillItemID(0);
				
				if (fake)	// Manual client load on plug doesn't create lootable PVP corpse
					new_corpse->SetPlayerKillItemID(0);

				MatchSystem *ms = zone->m_matchsystem;

				if (ms->IsActive())
					new_corpse->SetPlayerKillItemID(0);
				/*if (killerMob->CastToClient()->isgrouped) {
				Group* group = entity_list.GetGroupByClient(killerMob->CastToClient());
				if (group != 0)
				{
				for (int i = 0; i<6; i++)
				{
				if (group->members[i] != nullptr)
				{
				new_corpse->AllowPlayerLoot(group->members[i], i);
				}
				}
				}
				}*/
			}
			
			ClearPVPKill();

			entity_list.AddCorpse(new_corpse, GetID());
			SetID(0);

			//send the become corpse packet to everybody else in the zone.
			entity_list.QueueClients(this, &app2, true);

			LeftCorpse = true;
		}
	}
	else {
		BuffFadeDetrimental();
	}
	
	auto relogclearpack = new ServerPacket(ServerOP_AntiplugRelogClear, sizeof(AntiplugRelogClear_Struct));
	AntiplugRelogClear_Struct *rc = (AntiplugRelogClear_Struct *)relogclearpack->pBuffer;
	rc->ls_id = LSAccountID();
	worldserver.SendPacket(relogclearpack);
	delete relogclearpack;

	/*
	Reset AA reuse timers that need to be, live-like this is only Lay on Hands
	*/
	ResetOnDeathAlternateAdvancement();

	/*
	Reset reuse timer for classic skill based Lay on Hands (For tit I guess)
	*/
	if (GetClass() == PALADIN) // we could check if it's not expired I guess, but should be fine not to
		p_timers.Clear(&database, pTimerLayHands);

	/*
	Finally, send em home

	We change the mob variables, not pp directly, because Save() will copy
	from these and overwrite what we set in pp anyway
	*/

	if (LeftCorpse && (ClientVersionBit() & EQ::versions::maskSoFAndLater) && RuleB(Character, RespawnFromHover))
	{
		ClearDraggedCorpses();
		RespawnFromHoverTimer.Start(RuleI(Character, RespawnFromHoverTimer) * 1000);
		SendRespawnBinds();
	}
	else
	{
		if (isgrouped)
		{
			Group *g = GetGroup();
			if (g)
				g->MemberZoned(this);
		}

		Raid* r = entity_list.GetRaidByClient(this);

		if (r)
			r->MemberZoned(this);

		dead_timer.Start(5000, true);
		if (!matchdeath)
		{
			m_pp.zone_id = m_pp.binds[0].zoneId;
			m_pp.zoneInstance = m_pp.binds[0].instance_id;
			database.MoveCharacterToZone(this->CharacterID(), database.GetZoneName(m_pp.zone_id), -1, -1, -1);
		}
		else
		{
			m_pp.zone_id = zone->GetZoneID();
			m_pp.zoneInstance = 0;
			MatchSystem* ms = zone->m_matchsystem;
			database.MoveCharacterToZone(this->CharacterID(), zone->GetShortName(), ms->GetBindX(), ms->GetBindY(), ms->GetBindZ());
		}
		Save();
		if(!ClientFinishedLoading())
			database.ClearBuffsAndCoin(std::string(GetName()));
		GoToDeath();
	}

	/* QS: PlayerLogDeaths */
	if (RuleB(QueryServ, PlayerLogDeaths)) {
		const char * killer_name = "";
		if (killerMob && killerMob->GetCleanName()) { killer_name = killerMob->GetCleanName(); }
		std::string event_desc = StringFormat("Died in zoneid:%i instid:%i by '%s', spellid:%i, damage:%i", this->GetZoneID(), this->GetInstanceID(), killer_name, spell, damage);
		QServ->PlayerLogEvent(Player_Log_Deaths, this->CharacterID(), event_desc);
	}

	m_matchdeath = false;
	parse->EventPlayer(EVENT_DEATH_COMPLETE, this, buffer, 0);
	return true;
}

int Client::UpdateElo(Mob* killer, Mob* dead)
{
	int32 guild_killer_id = killer->CastToClient()->GuildID();
	int32 guild_dead_id = dead->CastToClient()->GuildID();
	int32 dead_rating;
	int32 killer_rating;

	if(guild_killer_id == guild_dead_id && guild_dead_id != -1) { return 0; }

	bool min_points = false;
	int32 point_diff;

	LogCombat("Killer Guild ID: [{}] Dead Guild ID: [{}]", guild_killer_id, guild_dead_id);

	Elo::Configuration elo_config(RuleI(Character, PVPEloMaxChange));
	uint16 current_elo = dead->CastToClient()->GetCurrentElo();
	uint16 killer_elo = killer->CastToClient()->GetCurrentElo();

	if(current_elo == 0) { current_elo = RuleI(Character, PVPEloInitial); }
	if(killer_elo == 0) { killer_elo = RuleI(Character, PVPEloInitial); }

	Elo::Player player1 (current_elo, elo_config);
	Elo::Player player2 (killer_elo, elo_config);
	Elo::Match match1 (player1, player2, Elo::LOSS, true);

	if(player1.rating >= 2000)
		player1.rating = 2000;

	if(player2.rating >= 2000)
		player2.rating = 2000;

	dead->CastToClient()->SetElo(player1.rating);
	killer->CastToClient()->SetElo(player2.rating);

	if(guild_dead_id > 0 && guild_killer_id > 0)
	{
		Elo::Configuration guild_elo(RuleI(Character, PVPEloMaxChange));
		uint16 dead_guild_elo = guild_mgr.DBGetElo(guild_dead_id);
		uint16 killer_guild_elo = guild_mgr.DBGetElo(guild_killer_id);

		if(dead_guild_elo == 0) { dead_guild_elo = RuleI(Character, PVPEloInitial); }
		if(killer_guild_elo == 0) { killer_guild_elo = RuleI(Character, PVPEloInitial); }

		Elo::Player player3 (dead_guild_elo, guild_elo);
		Elo::Player player4 (killer_guild_elo, guild_elo);
		Elo::Match  match2 (player3, player4, Elo::LOSS, true);

		if(player3.rating >= 2000)
			player3.rating = 2000;

		if(player4.rating >= 2000)
			player4.rating = 2000;

		guild_mgr.DBSetElo(guild_dead_id, player3.rating);
		guild_mgr.DBSetElo(guild_killer_id, player4.rating);
		dead_rating = player3.rating;
		killer_rating = player4.rating;
	}

	if(guild_dead_id > 0 && guild_killer_id == -1)
	{
		Elo::Configuration guild_elo(RuleI(Character, PVPEloMaxChange));
		uint16 dead_guild_elo = guild_mgr.DBGetElo(guild_dead_id);
		uint16 killer_guild_elo = killer->CastToClient()->GetCurrentElo();

		if(dead_guild_elo == 0) { dead_guild_elo = RuleI(Character, PVPEloInitial); }
		if(killer_guild_elo == 0) { killer_guild_elo = RuleI(Character, PVPEloInitial); }

		Elo::Player player3 (dead_guild_elo, guild_elo);
		Elo::Player player4 (killer_guild_elo, guild_elo);
		Elo::Match  match2 (player3, player4, Elo::LOSS, true);

		if(player3.rating >= 2000)
			player3.rating = 2000;

		if(player4.rating >= 2000)
			player4.rating = 2000;

		dead_rating = player3.rating;
		killer_rating = player4.rating;

		guild_mgr.DBSetElo(guild_dead_id, player3.rating);
		killer->CastToClient()->SetElo(player4.rating);
	}

	if(guild_dead_id == -1 && guild_killer_id == -1)
	{
		min_points = true;
		return RuleI(Character, PVPMinPoints);
	}

	if(guild_dead_id == -1 && guild_killer_id > 0)
	{
		Elo::Configuration guild_elo(RuleI(Character, PVPEloMaxChange));
		uint16 dead_guild_elo = dead->CastToClient()->GetCurrentElo();
		uint16 killer_guild_elo = guild_mgr.DBGetElo(guild_killer_id);

		if(dead_guild_elo == 0) { dead_guild_elo = RuleI(Character, PVPEloInitial); }
		if(killer_guild_elo == 0) { killer_guild_elo = RuleI(Character, PVPEloInitial); }

		Elo::Player player3 (dead_guild_elo, guild_elo);
		Elo::Player player4 (killer_guild_elo, guild_elo);
		Elo::Match  match2 (player3, player4, Elo::LOSS, true);

		if(player3.rating >= 2000)
			player3.rating = 2000;

		if(player4.rating >= 2000)
			player4.rating = 2000;

		dead_rating = player3.rating;
		killer_rating = player4.rating;

		dead->CastToClient()->SetElo(player3.rating);
		guild_mgr.DBSetElo(guild_killer_id, player4.rating);
	}

	//Assign points
	float points;
	point_diff = static_cast<int32>(dead_rating - killer_rating);

	if(point_diff >= RuleI(Character, PVPRatingMaxPoints))
	{
		point_diff = RuleI(Character, PVPRatingMaxPoints);
	}
	if(point_diff <= (RuleI(Character, PVPRatingMaxPoints) * -1))
	{
		point_diff = (RuleI(Character, PVPRatingMaxPoints) * -1);
	}

	points = (0.06 * point_diff)+10;
	points *= RuleI(Character, PVPPointsMultiplier);

	if(points < RuleI(Character, PVPMinPoints))
		points = RuleI(Character, PVPMinPoints);

	if(points > RuleI(Character, PVPMaxPoints))
		points = RuleI(Character, PVPMaxPoints);

	LogCombat("Killer rating: [{}] Dead rating: [{}] Points: [{}] Point Diff: [{}]", killer_rating, dead_rating, points, point_diff);

	return static_cast<int32>(points);
}

void NPC::Damage(Mob* other, int32 damage, uint16 spell_id, EQ::skills::SkillType attack_skill, bool avoidable, int8 buffslot, bool iBuffTic, eSpecialAttacks special) {
	if (spell_id == 0)
		spell_id = SPELL_UNKNOWN;

	//handle EVENT_ATTACK. Resets after we have not been attacked for 12 seconds
	if (attacked_timer.Check())
	{
		LogCombat("Triggering EVENT_ATTACK due to attack by [{}]", other ? other->GetName() : "nullptr");
		parse->EventNPC(EVENT_ATTACK, this, other, "", 0);
	}
	attacked_timer.Start(CombatEventTimer_expire);

	if (!IsEngaged())
		zone->AddAggroMob();

	if (GetClass() == LDON_TREASURE)
	{
		if (IsLDoNLocked() && GetLDoNLockedSkill() != LDoNTypeMechanical)
		{
			damage = -5;
		}
		else
		{
			if (IsLDoNTrapped())
			{
				MessageString(Chat::Red, LDON_ACCIDENT_SETOFF2);
				SpellFinished(GetLDoNTrapSpellID(), other, EQ::spells::CastingSlot::Item, 0, -1, spells[GetLDoNTrapSpellID()].ResistDiff, false);
				SetLDoNTrapSpellID(0);
				SetLDoNTrapped(false);
				SetLDoNTrapDetected(false);
			}
		}
	}

	//do a majority of the work...
	CommonDamage(other, damage, spell_id, attack_skill, avoidable, buffslot, iBuffTic, special);

	if (damage > 0) {
		SendHPUpdate();
		//see if we are gunna start fleeing
		if (!IsPet()) CheckFlee();
	}
}

bool NPC::Death(Mob* killer_mob, int32 damage, uint16 spell, EQ::skills::SkillType attack_skill)
{
	LogCombat("Fatal blow dealt by [{}] with [{}] damage, spell [{}], skill [{}]",
		((killer_mob) ? (killer_mob->GetName()) : ("[nullptr]")), damage, spell, attack_skill);

	int isPet = IsPet();
	int ownerIsClient = 0;
	if (isPet)
		ownerIsClient = GetOwner()->IsClient();

	bool npcfinish = false;

	Mob *oos = nullptr;
	if (killer_mob) {
		oos = killer_mob->GetOwnerOrSelf();

		char buffer[48] = { 0 };
		snprintf(buffer, 47, "%d %d %d %d", killer_mob->GetID(), damage, spell, static_cast<int>(attack_skill));
		
		if (killer_mob->IsNPC() && (!killer_mob->IsPet() || !killer_mob->GetUltimateOwner()->IsClient()) && !RuleB(World, AllowExpGuardKilling))
			npcfinish = true;

		if (parse->EventNPC(EVENT_DEATH, this, oos, buffer, 0) != 0) {
			if (GetHP() < 0) {
				SetHP(0);
			}
			return false;
		}

		if (killer_mob->IsClient() && (spell != SPELL_UNKNOWN) && damage > 0) {
			char val1[20] = { 0 };

			entity_list.MessageCloseString(
				this, /* Sender */
				false, /* Skip Sender */
				RuleI(Range, DamageMessages),
				Chat::NonMelee, /* 283 */
				HIT_NON_MELEE, /* %1 hit %2 for %3 points of non-melee damage. */
				killer_mob->GetCleanName(), /* Message1 */
				GetCleanName(), /* Message2 */
				ConvertArray(damage, val1) /* Message3 */
			);
		}
	}
	else {
		char buffer[48] = { 0 };
		snprintf(buffer, 47, "%d %d %d %d", 0, damage, spell, static_cast<int>(attack_skill));

		if (parse->EventNPC(EVENT_DEATH, this, nullptr, buffer, 0) != 0) {
			if (GetHP() < 0) {
				SetHP(0);
			}
			return false;
		}
	}

	if (IsEngaged()) {
		zone->DelAggroMob();
		Log(Logs::Detail, Logs::Attack, "%s Mobs currently Aggro %i", __FUNCTION__, zone->MobsAggroCount());
	}

	SetHP(0);
	SetPet(0);

	if (GetSwarmOwner()) {
		Mob* owner = entity_list.GetMobID(GetSwarmOwner());
		if (owner)
			owner->SetTempPetCount(owner->GetTempPetCount() - 1);
	}

	Mob* killer = GetHateDamageTop(this);

	entity_list.RemoveFromTargets(this, p_depop);

	if (p_depop == true)
		return false;

	HasAISpellEffects = false;
	BuffFadeAll();
	uint8 killed_level = GetLevel();

	if (GetClass() == LDON_TREASURE) { // open chest
		auto outapp = new EQApplicationPacket(OP_Animation, sizeof(Animation_Struct));
		Animation_Struct* anim = (Animation_Struct*)outapp->pBuffer;
		anim->spawnid = GetID();
		anim->action = 0x0F;
		anim->speed = 10;
		entity_list.QueueCloseClients(this, outapp);
		safe_delete(outapp);
	}

	auto app = new EQApplicationPacket(OP_Death, sizeof(Death_Struct));
	Death_Struct* d = (Death_Struct*)app->pBuffer;
	d->spawn_id = GetID();
	d->killer_id = killer_mob ? killer_mob->GetID() : 0;
	d->bindzoneid = 0;
	d->spell_id = spell == SPELL_UNKNOWN ? 0xffffffff : spell;
	d->attack_skill = SkillDamageTypes[attack_skill];
	d->damage = damage;
	app->priority = 6;
	entity_list.QueueClients(killer_mob, app, false);

	safe_delete(app);

	if (respawn2) {
		respawn2->DeathReset(1);
	}

	if (killer_mob && GetClass() != LDON_TREASURE)
		hate_list.AddEntToHateList(killer_mob, damage);

	Mob *give_exp = hate_list.GetDamageTopOnHateList(this);

	if (give_exp == nullptr)
		give_exp = killer;

	if (give_exp && give_exp->HasOwner()) {

		bool ownerInGroup = false;
		if ((give_exp->HasGroup() && give_exp->GetGroup()->IsGroupMember(give_exp->GetUltimateOwner()))
			|| (give_exp->IsPet() && (give_exp->GetOwner()->IsClient()
				|| (give_exp->GetOwner()->HasGroup() && give_exp->GetOwner()->GetGroup()->IsGroupMember(give_exp->GetOwner()->GetUltimateOwner())))))
			ownerInGroup = true;

		give_exp = give_exp->GetUltimateOwner();

#ifdef BOTS
		if (!RuleB(Bots, BotGroupXP) && !ownerInGroup) {
			give_exp = nullptr;
		}
#endif //BOTS
	}

	if (give_exp && give_exp->IsTempPet() && give_exp->IsPetOwnerClient()) {
		if (give_exp->IsNPC() && give_exp->CastToNPC()->GetSwarmOwner()) {
			Mob* temp_owner = entity_list.GetMobID(give_exp->CastToNPC()->GetSwarmOwner());
			if (temp_owner)
				give_exp = temp_owner;
		}
	}
	
	if (npcfinish)
		give_exp = killer_mob;

	int PlayerCount = 0; // QueryServ Player Counting

	Client *give_exp_client = nullptr;
	if (give_exp && give_exp->IsClient())
		give_exp_client = give_exp->CastToClient();
	
	//do faction hits even if we are a merchant, so long as a player killed us
	if (give_exp_client && !RuleB(NPC, EnableMeritBasedFaction))
		hate_list.DoFactionHits(GetNPCFactionID());

	bool IsLdonTreasure = (this->GetClass() == LDON_TREASURE);

	if (give_exp_client && !IsCorpse()) {
		Group *kg = entity_list.GetGroupByClient(give_exp_client);
		Raid *kr = entity_list.GetRaidByClient(give_exp_client);

		int32 finalxp = give_exp_client->GetExperienceForKill(this);
		finalxp = give_exp_client->mod_client_xp(finalxp, this);
		if(GetNPCGuildID() > 0)
			finalxp = 0;
		
		if (kr) {
			if (!IsLdonTreasure && MerchantType == 0) {
				if (!(isPet && ownerIsClient))
					kr->SplitExp((finalxp), this);
				if (killer_mob && (kr->IsRaidMember(killer_mob->GetName()) || kr->IsRaidMember(killer_mob->GetUltimateOwner()->GetName())))
					killer_mob->TrySpellOnKill(killed_level, spell);
			}

			/* Send the EVENT_KILLED_MERIT event for all raid members */
			for (int i = 0; i < MAX_RAID_MEMBERS; i++) {
				if (kr->members[i].member != nullptr && kr->members[i].member->IsClient()) { // If Group Member is Client
					Client *c = kr->members[i].member;
					parse->EventNPC(EVENT_KILLED_MERIT, this, c, "killed", 0);

					if (RuleB(NPC, EnableMeritBasedFaction))
						c->SetFactionLevel(c->CharacterID(), GetNPCFactionID(), c->GetBaseClass(), c->GetBaseRace(), c->GetDeity());

					mod_npc_killed_merit(kr->members[i].member);

					if (RuleB(TaskSystem, EnableTaskSystem))
						kr->members[i].member->UpdateTasksOnKill(GetNPCTypeID());
					PlayerCount++;
				}
			}

			// QueryServ Logging - Raid Kills
			if (RuleB(QueryServ, PlayerLogNPCKills)) {
				auto pack =
					new ServerPacket(ServerOP_QSPlayerLogNPCKills,
						sizeof(QSPlayerLogNPCKill_Struct) +
						(sizeof(QSPlayerLogNPCKillsPlayers_Struct) * PlayerCount));
				PlayerCount = 0;
				QSPlayerLogNPCKill_Struct* QS = (QSPlayerLogNPCKill_Struct*)pack->pBuffer;
				QS->s1.NPCID = this->GetNPCTypeID();
				QS->s1.ZoneID = this->GetZoneID();
				QS->s1.Type = 2; // Raid Fight
				for (int i = 0; i < MAX_RAID_MEMBERS; i++) {
					if (kr->members[i].member != nullptr && kr->members[i].member->IsClient()) { // If Group Member is Client
						Client *c = kr->members[i].member;
						QS->Chars[PlayerCount].char_id = c->CharacterID();
						PlayerCount++;
					}
				}
				worldserver.SendPacket(pack); // Send Packet to World
				safe_delete(pack);
			}
			// End QueryServ Logging

		}
		else if (give_exp_client->IsGrouped() && kg != nullptr) {
			if (!IsLdonTreasure && MerchantType == 0) {
				if (!(isPet && ownerIsClient))
					kg->SplitExp((finalxp), this);
				if (killer_mob && (kg->IsGroupMember(killer_mob->GetName()) || kg->IsGroupMember(killer_mob->GetUltimateOwner()->GetName())))
					killer_mob->TrySpellOnKill(killed_level, spell);
			}

			/* Send the EVENT_KILLED_MERIT event and update kill tasks
			* for all group members */
			for (int i = 0; i < MAX_GROUP_MEMBERS; i++) {
				if (kg->members[i] != nullptr && kg->members[i]->IsClient()) { // If Group Member is Client
					Client *c = kg->members[i]->CastToClient();
					parse->EventNPC(EVENT_KILLED_MERIT, this, c, "killed", 0);

					if (RuleB(NPC, EnableMeritBasedFaction))
						c->SetFactionLevel(c->CharacterID(), GetNPCFactionID(), c->GetBaseClass(), c->GetBaseRace(), c->GetDeity());

					mod_npc_killed_merit(c);

					if (RuleB(TaskSystem, EnableTaskSystem))
						c->UpdateTasksOnKill(GetNPCTypeID());

					PlayerCount++;
				}
			}

			// QueryServ Logging - Group Kills
			if (RuleB(QueryServ, PlayerLogNPCKills)) {
				auto pack =
					new ServerPacket(ServerOP_QSPlayerLogNPCKills,
						sizeof(QSPlayerLogNPCKill_Struct) +
						(sizeof(QSPlayerLogNPCKillsPlayers_Struct) * PlayerCount));
				PlayerCount = 0;
				QSPlayerLogNPCKill_Struct* QS = (QSPlayerLogNPCKill_Struct*)pack->pBuffer;
				QS->s1.NPCID = this->GetNPCTypeID();
				QS->s1.ZoneID = this->GetZoneID();
				QS->s1.Type = 1; // Group Fight
				for (int i = 0; i < MAX_GROUP_MEMBERS; i++) {
					if (kg->members[i] != nullptr && kg->members[i]->IsClient()) { // If Group Member is Client
						Client *c = kg->members[i]->CastToClient();
						QS->Chars[PlayerCount].char_id = c->CharacterID();
						PlayerCount++;
					}
				}
				worldserver.SendPacket(pack); // Send Packet to World
				safe_delete(pack);
			}
			// End QueryServ Logging
		}
		else {
			if (!IsLdonTreasure && MerchantType == 0) {
				int conlevel = give_exp->GetLevelCon(GetLevel());
				if (conlevel != CON_GRAY) {
					if (!GetOwner() || (GetOwner() && !GetOwner()->IsClient())) {
						if (!(isPet && ownerIsClient))
							give_exp_client->AddEXP((finalxp), conlevel);
						if (killer_mob && (killer_mob->GetID() == give_exp_client->GetID() || killer_mob->GetUltimateOwner()->GetID() == give_exp_client->GetID()))
							killer_mob->TrySpellOnKill(killed_level, spell);
					}
				}
			}

			/* Send the EVENT_KILLED_MERIT event */
			parse->EventNPC(EVENT_KILLED_MERIT, this, give_exp_client, "killed", 0);

			if (RuleB(NPC, EnableMeritBasedFaction))
				give_exp_client->SetFactionLevel(give_exp_client->CharacterID(), GetNPCFactionID(), give_exp_client->GetBaseClass(),
					give_exp_client->GetBaseRace(), give_exp_client->GetDeity());

			mod_npc_killed_merit(give_exp_client);

			if (RuleB(TaskSystem, EnableTaskSystem))
				give_exp_client->UpdateTasksOnKill(GetNPCTypeID());

			// QueryServ Logging - Solo
			if (RuleB(QueryServ, PlayerLogNPCKills)) {
				auto pack = new ServerPacket(ServerOP_QSPlayerLogNPCKills,
					sizeof(QSPlayerLogNPCKill_Struct) +
					(sizeof(QSPlayerLogNPCKillsPlayers_Struct) * 1));
				QSPlayerLogNPCKill_Struct* QS = (QSPlayerLogNPCKill_Struct*)pack->pBuffer;
				QS->s1.NPCID = this->GetNPCTypeID();
				QS->s1.ZoneID = this->GetZoneID();
				QS->s1.Type = 0; // Solo Fight
				Client *c = give_exp_client;
				QS->Chars[0].char_id = c->CharacterID();
				PlayerCount++;
				worldserver.SendPacket(pack); // Send Packet to World
				safe_delete(pack);
			}
			// End QueryServ Logging
		}
	}

	if (!HasOwner() && !IsMerc() && class_ != MERCHANT && class_ != ADVENTUREMERCHANT && !GetSwarmInfo()
		&& MerchantType == 0 && ((killer && (killer->IsClient() || (killer->HasOwner() && killer->GetUltimateOwner()->IsClient()) ||
		(killer->IsNPC() && killer->CastToNPC()->GetSwarmInfo() && killer->CastToNPC()->GetSwarmInfo()->GetOwner() && killer->CastToNPC()->GetSwarmInfo()->GetOwner()->IsClient())))
			|| (killer_mob && IsLdonTreasure)))
	{
		if (killer != 0) {
			if (killer->GetOwner() != 0 && killer->GetOwner()->IsClient())
				killer = killer->GetOwner();

			if (killer->IsClient() && !killer->CastToClient()->GetGM())
				this->CheckTrivialMinMaxLevelDrop(killer);
		}
		if (RuleB(Character, EnableXTargetting))
			entity_list.RemoveFromAutoXTargets(this);
		uint16 emoteid = this->GetEmoteID();
		auto corpse = new Corpse(this, &itemlist, GetNPCTypeID(), &NPCTypedata,
			level > 54 ? RuleI(NPC, MajorNPCCorpseDecayTimeMS)
			: RuleI(NPC, MinorNPCCorpseDecayTimeMS));
		entity_list.LimitRemoveNPC(this);
		entity_list.AddCorpse(corpse, GetID());

		entity_list.UnMarkNPC(GetID());
		entity_list.RemoveNPC(GetID());

		// entity_list.RemoveMobFromCloseLists(this);
		close_mobs.clear();

		this->SetID(0);

		if (killer != 0 && emoteid != 0)
			corpse->CastToNPC()->DoNPCEmote(AFTERDEATH, emoteid, killer);
		if (killer != 0 && killer->IsClient()) {
			corpse->AllowPlayerLoot(killer, 0);
			if (killer->IsGrouped()) {
				Group* group = entity_list.GetGroupByClient(killer->CastToClient());
				if (group != 0) {
					for (int i = 0; i<6; i++) { // Doesnt work right, needs work
						if (group->members[i] != nullptr) {
							corpse->AllowPlayerLoot(group->members[i], i);
						}
					}
				}
			}
			else if (killer->IsRaidGrouped()) {
				Raid* r = entity_list.GetRaidByClient(killer->CastToClient());
				if (r) {
					int i = 0;
					for (int x = 0; x < MAX_RAID_MEMBERS; x++) {
						switch (r->GetLootType()) {
						case 0:
						case 1:
							if (r->members[x].member && r->members[x].IsRaidLeader) {
								corpse->AllowPlayerLoot(r->members[x].member, i);
								i++;
							}
							break;
						case 2:
							if (r->members[x].member && r->members[x].IsRaidLeader) {
								corpse->AllowPlayerLoot(r->members[x].member, i);
								i++;
							}
							else if (r->members[x].member && r->members[x].IsGroupLeader) {
								corpse->AllowPlayerLoot(r->members[x].member, i);
								i++;
							}
							break;
						case 3:
							if (r->members[x].member && r->members[x].IsLooter) {
								corpse->AllowPlayerLoot(r->members[x].member, i);
								i++;
							}
							break;
						case 4:
							if (r->members[x].member) {
								corpse->AllowPlayerLoot(r->members[x].member, i);
								i++;
							}
							break;
						}
					}
				}
			}
		}
		else if (killer_mob && IsLdonTreasure) {
			auto u_owner = killer_mob->GetUltimateOwner();
			if (u_owner->IsClient())
				corpse->AllowPlayerLoot(u_owner, 0);
		}

		if (zone && zone->adv_data) {
			ServerZoneAdventureDataReply_Struct *sr = (ServerZoneAdventureDataReply_Struct*)zone->adv_data;
			if (sr->type == Adventure_Kill) {
				zone->DoAdventureCountIncrease();
			}
			else if (sr->type == Adventure_Assassinate) {
				if (sr->data_id == GetNPCTypeID()) {
					zone->DoAdventureCountIncrease();
				}
				else {
					zone->DoAdventureAssassinationCountIncrease();
				}
			}
		}
	}
	else if (RuleB(Character, EnableXTargetting)) {
		entity_list.RemoveFromXTargets(this);
	}

	// Parse quests even if we're killed by an NPC
	if (oos) {
		mod_npc_killed(oos);

		uint16 emoteid = this->GetEmoteID();
		if (emoteid != 0)
			this->DoNPCEmote(ONDEATH, emoteid, oos);
		if (oos->IsNPC()) {
			parse->EventNPC(EVENT_NPC_SLAY, oos->CastToNPC(), this, "", 0);
			uint16 emoteid = oos->GetEmoteID();
			if (emoteid != 0)
				oos->CastToNPC()->DoNPCEmote(KILLEDNPC, emoteid, oos);
			killer_mob->TrySpellOnKill(killed_level, spell);
		}
	}

	WipeHateList();
	p_depop = true;

	if (killer_mob && killer_mob->GetTarget() == this) //we can kill things without having them targeted
		killer_mob->SetTarget(nullptr); //via AE effects and such..

	entity_list.UpdateFindableNPCState(this, true);

	char buffer[48] = { 0 };
	snprintf(buffer, 47, "%d %d %d %d", killer_mob ? killer_mob->GetID() : 0, damage, spell, static_cast<int>(attack_skill));
	parse->EventNPC(EVENT_DEATH_COMPLETE, this, oos, buffer, 0);

	/* Zone controller process EVENT_DEATH_ZONE (Death events) */
	if (RuleB(Zone, UseZoneController)) {
		if (entity_list.GetNPCByNPCTypeID(ZONE_CONTROLLER_NPC_ID) && this->GetNPCTypeID() != ZONE_CONTROLLER_NPC_ID) {
			char data_pass[100] = { 0 };
			snprintf(data_pass, 99, "%d %d %d %d %d", killer_mob ? killer_mob->GetID() : 0, damage, spell, static_cast<int>(attack_skill), this->GetNPCTypeID());
			parse->EventNPC(EVENT_DEATH_ZONE, entity_list.GetNPCByNPCTypeID(ZONE_CONTROLLER_NPC_ID)->CastToNPC(), nullptr, data_pass, 0);
		}
	}

	return true;
}

void Mob::AddToHateList(Mob* other, uint32 hate /*= 0*/, int32 damage /*= 0*/, bool iYellForHelp /*= true*/, bool bFrenzy /*= false*/, bool iBuffTic /*= false*/, uint16 spell_id, bool pet_command)
{
	if (!other)
		return;

	if (other == this)
		return;

	if (other->IsTrap())
		return;

	if (damage < 0) {
		hate = 1;
	}

	if (iYellForHelp)
		SetPrimaryAggro(true);
	else
		SetAssistAggro(true);

	bool wasengaged = IsEngaged();
	Mob* owner = other->GetOwner();
	Mob* mypet = this->GetPet();
	Mob* myowner = this->GetOwner();
	Mob* targetmob = this->GetTarget();
	bool on_hatelist = CheckAggro(other);

	if (other) {
		AddRampage(other);
		if (on_hatelist) { // odd reason, if you're not on the hate list, subtlety etc don't apply!
						   // Spell Casting Subtlety etc
			int hatemod = 100 + other->spellbonuses.hatemod + other->itembonuses.hatemod + other->aabonuses.hatemod;

			if (hatemod < 1)
				hatemod = 1;
			hate = ((hate * (hatemod)) / 100);
		}
		else {
			hate += 100; // 100 bonus initial aggro
		}
	}

	// Pet that is /pet hold on will not add to their hate list if they're not engaged
	// Pet that is /pet hold on and /pet focus on will not add others to their hate list
	// Pet that is /pet ghold on will never add to their hate list unless /pet attack or /pet qattack

	// we skip these checks if it's forced through a pet command
	if (!pet_command) {
		if (IsPet()) {
			if ((IsGHeld() || (IsHeld() && IsFocused())) && !on_hatelist) // we want them to be able to climb the hate list
				return;
			if ((IsHeld() || IsPetStop() || IsPetRegroup()) && !wasengaged) // not 100% sure on stop/regroup kind of hard to test, but regroup is like "classic hold"
				return;
		}
	}

	if (other->IsNPC() && (other->IsPet() || other->CastToNPC()->GetSwarmOwner() > 0))
		TryTriggerOnValueAmount(false, false, false, true);

	if (IsClient() && !IsAIControlled())
		return;

	if (IsFamiliar() || GetSpecialAbility(IMMUNE_AGGRO))
		return;

	if (spell_id != SPELL_UNKNOWN && NoDetrimentalSpellAggro(spell_id))
		return;

	if (other == myowner)
		return;

	if (other->GetSpecialAbility(IMMUNE_AGGRO_ON))
		return;

	if (GetSpecialAbility(NPC_TUNNELVISION)) {
		int tv_mod = GetSpecialAbilityParam(NPC_TUNNELVISION, 0);

		Mob *top = GetTarget();
		if (top && top != other) {
			if (tv_mod) {
				float tv = tv_mod / 100.0f;
				hate *= tv;
			}
			else {
				hate *= RuleR(Aggro, TunnelVisionAggroMod);
			}
		}
	}
	// first add self

	// The damage on the hate list is used to award XP to the killer. This check is to prevent Killstealing.
	// e.g. Mob has 5000 hit points, Player A melees it down to 500 hp, Player B executes a headshot (10000 damage).
	// If we add 10000 damage, Player B would get the kill credit, so we only award damage credit to player B of the
	// amount of HP the mob had left.
	//
	if (damage > GetHP())
		damage = GetHP();

	if (spellbonuses.ImprovedTaunt[1] && (GetLevel() < spellbonuses.ImprovedTaunt[0])
		&& other && (buffs[spellbonuses.ImprovedTaunt[2]].casterid != other->GetID()))
		hate = (hate*spellbonuses.ImprovedTaunt[1]) / 100;

	hate_list.AddEntToHateList(other, hate, damage, bFrenzy, !iBuffTic);

	if (other->IsClient() && !on_hatelist && !IsOnFeignMemory(other->CastToClient()) && RuleB(Character, EnableXTargetting))
		other->CastToClient()->AddAutoXTarget(this);

#ifdef BOTS
	// if other is a bot, add the bots client to the hate list
	while (other->IsBot()) {

		auto other_ = other->CastToBot();
		if (!other_ || !other_->GetBotOwner()) {
			break;
		}

		auto owner_ = other_->GetBotOwner()->CastToClient();
		if (!owner_ || owner_->IsDead() || !owner_->InZone()) { // added isdead and inzone checks to avoid issues in AddAutoXTarget(...) below
			break;
		}

		if (owner_->GetFeigned()) {
			AddFeignMemory(owner_);
		}
		else if (!hate_list.IsEntOnHateList(owner_)) {

			hate_list.AddEntToHateList(owner_, 0, 0, false, true);
			if (RuleB(Character, EnableXTargetting))
				owner_->AddAutoXTarget(this); // this was being called on dead/out-of-zone clients
		}

		break;
	}
#endif //BOTS

	// if other is a merc, add the merc client to the hate list
	if (other->IsMerc()) {
		if (other->CastToMerc()->GetMercOwner() && other->CastToMerc()->GetMercOwner()->CastToClient()->GetFeigned()) {
			AddFeignMemory(other->CastToMerc()->GetMercOwner()->CastToClient());
		}
		else {
			if (!hate_list.IsEntOnHateList(other->CastToMerc()->GetMercOwner()))
				hate_list.AddEntToHateList(other->CastToMerc()->GetMercOwner(), 0, 0, false, true);
			// if mercs are reworked to include adding 'this' to owner's xtarget list, this should reflect bots code above
		}
	} //MERC

	  // then add pet owner if there's one
	if (owner) { // Other is a pet, add him and it
				 // EverHood 6/12/06
				 // Can't add a feigned owner to hate list
		if (owner->IsClient() && owner->CastToClient()->GetFeigned()) {
			//they avoid hate due to feign death...
		}
		else {
			// cb:2007-08-17
			// owner must get on list, but he's not actually gained any hate yet
			if (!owner->GetSpecialAbility(IMMUNE_AGGRO))
			{
				if (owner->IsClient() && !CheckAggro(owner) && RuleB(Character, EnableXTargetting))
					owner->CastToClient()->AddAutoXTarget(this);
				hate_list.AddEntToHateList(owner, 0, 0, false, !iBuffTic);
			}
		}
	}

	if (mypet && !mypet->IsHeld() && !mypet->IsPetStop()) { // I have a pet, add other to it
		if (!mypet->IsFamiliar() && !mypet->GetSpecialAbility(IMMUNE_AGGRO))
			mypet->hate_list.AddEntToHateList(other, 0, 0, bFrenzy);
	}
	else if (myowner) { // I am a pet, add other to owner if it's NPC/LD
		if (myowner->IsAIControlled() && !myowner->GetSpecialAbility(IMMUNE_AGGRO))
			myowner->hate_list.AddEntToHateList(other, 0, 0, bFrenzy);
	}

	if (other->GetTempPetCount())
		entity_list.AddTempPetsToHateList(other, this, bFrenzy);

	if (!wasengaged) {
		if (IsNPC() && other->IsClient() && other->CastToClient())
			parse->EventNPC(EVENT_AGGRO, this->CastToNPC(), other, "", 0);
		AI_Event_Engaged(other, iYellForHelp);
	}
}

// this is called from Damage() when 'this' is attacked by 'other.
// 'this' is the one being attacked
// 'other' is the attacker
// a damage shield causes damage (or healing) to whoever attacks the wearer
// a reverse ds causes damage to the wearer whenever it attack someone
// given this, a reverse ds must be checked each time the wearer is attacking
// and not when they're attacked
//a damage shield on a spell is a negative value but on an item it's a positive value so add the spell value and subtract the item value to get the end ds value
void Mob::DamageShield(Mob* attacker, bool spell_ds) {

	if (!attacker || this == attacker)
		return;

	int DS = 0;
	int rev_ds = 0;
	uint16 spellid = 0;

	if (!spell_ds)
	{
		DS = spellbonuses.DamageShield;
		rev_ds = attacker->spellbonuses.ReverseDamageShield;

		if (spellbonuses.DamageShieldSpellID != 0 && spellbonuses.DamageShieldSpellID != SPELL_UNKNOWN)
			spellid = spellbonuses.DamageShieldSpellID;
	}
	else {
		DS = spellbonuses.SpellDamageShield;
		rev_ds = 0;
		// This ID returns "you are burned", seemed most appropriate for spell DS
		spellid = 2166;
	}

	if (DS == 0 && rev_ds == 0)
		return;

	LogCombat("Applying Damage Shield of value [{}] to [{}]", DS, attacker->GetName());

	//invert DS... spells yield negative values for a true damage shield
	if (DS < 0) {
		if (!spell_ds) {

			DS += aabonuses.DamageShield; //Live AA - coat of thistles. (negative value)
			DS -= itembonuses.DamageShield; //+Damage Shield should only work when you already have a DS spell

											//Spell data for damage shield mitigation shows a negative value for spells for clients and positive
											//value for spells that effect pets. Unclear as to why. For now will convert all positive to be consistent.
			if (attacker->IsOffHandAtk()) {
				int32 mitigation = attacker->itembonuses.DSMitigationOffHand +
					attacker->spellbonuses.DSMitigationOffHand +
					attacker->aabonuses.DSMitigationOffHand;
				DS -= DS * mitigation / 100;
			}
			DS -= DS * attacker->itembonuses.DSMitigation / 100;
		}
		attacker->Damage(this, -DS, spellid, EQ::skills::SkillAbjuration/*hackish*/, false);
		//we can assume there is a spell now
		auto outapp = new EQApplicationPacket(OP_Damage, sizeof(CombatDamage_Struct));
		CombatDamage_Struct* cds = (CombatDamage_Struct*)outapp->pBuffer;
		cds->target = attacker->GetID();
		cds->source = GetID();
		cds->type = spellbonuses.DamageShieldType;
		cds->spellid = 0x0;
		cds->damage = DS;
		entity_list.QueueCloseClients(this, outapp);
		safe_delete(outapp);
	}
	else if (DS > 0 && !spell_ds) {
		//we are healing the attacker...
		attacker->HealDamage(DS);
		//TODO: send a packet???
	}

	//Reverse DS
	//this is basically a DS, but the spell is on the attacker, not the attackee
	//if we've gotten to this point, we know we know "attacker" hit "this" (us) for damage & we aren't invulnerable
	uint16 rev_ds_spell_id = SPELL_UNKNOWN;

	if (spellbonuses.ReverseDamageShieldSpellID != 0 && spellbonuses.ReverseDamageShieldSpellID != SPELL_UNKNOWN)
		rev_ds_spell_id = spellbonuses.ReverseDamageShieldSpellID;

	if (rev_ds < 0) {
		LogCombat("Applying Reverse Damage Shield of value [{}] to [{}]", rev_ds, attacker->GetName());
		attacker->Damage(this, -rev_ds, rev_ds_spell_id, EQ::skills::SkillAbjuration/*hackish*/, false); //"this" (us) will get the hate, etc. not sure how this works on Live, but it'll works for now, and tanks will love us for this
																											//do we need to send a damage packet here also?
	}
}

uint8 Mob::GetWeaponDamageBonus(const EQ::ItemData *weapon, bool offhand)
{
	// dev quote with old and new formulas
	// https://forums.daybreakgames.com/eq/index.php?threads/test-update-09-17-15.226618/page-5#post-3326194
	//
	// We assume that the level check is done before calling this function and sinister strikes is checked before
	// calling for offhand DB
	auto level = GetLevel();
	if (!weapon)
		return 1 + ((level - 28) / 3); // how does weaponless scale?

	auto delay = weapon->Delay;
	if (weapon->IsType1HWeapon() || weapon->ItemType == EQ::item::ItemTypeMartial) {
		// we assume sinister strikes is checked before calling here
		if (!offhand) {
			if (delay <= 39)
				return 1 + ((level - 28) / 3);
			else if (delay < 43)
				return 2 + ((level - 28) / 3) + ((delay - 40) / 3);
			else if (delay < 45)
				return 3 + ((level - 28) / 3) + ((delay - 40) / 3);
			else if (delay >= 45)
				return 4 + ((level - 28) / 3) + ((delay - 40) / 3);
		}
		else {
			return 1 + ((level - 40) / 3) * (delay / 30); // YOOO shit's useless waste of AAs
		}
	}
	else {
		// 2h damage bonus
		int damage_bonus = 1 + (level - 28) / 3;
		if (delay <= 27)
			return damage_bonus + 1;
		// Client isn't reflecting what the dev quoted, this matches better
		if (level > 29) {
			int level_bonus = (level - 30) / 5 + 1;
			if (level > 50) {
				level_bonus++;
				int level_bonus2 = level - 50;
				if (level > 67)
					level_bonus2 += 5;
				else if (level > 59)
					level_bonus2 += 4;
				else if (level > 58)
					level_bonus2 += 3;
				else if (level > 56)
					level_bonus2 += 2;
				else if (level > 54)
					level_bonus2++;
				level_bonus += level_bonus2 * delay / 40;
			}
			damage_bonus += level_bonus;
		}
		if (delay >= 40) {
			int delay_bonus = (delay - 40) / 3 + 1;
			if (delay >= 45)
				delay_bonus += 2;
			else if (delay >= 43)
				delay_bonus++;
			damage_bonus += delay_bonus;
		}
		return damage_bonus;
	}

	return 0;
}

int Mob::GetHandToHandDamage(void)
{
	if (RuleB(Combat, UseRevampHandToHand)) {
		// everyone uses this in the revamp!
		int skill = GetSkill(EQ::skills::SkillHandtoHand);
		int epic = 0;
		if (IsClient() && CastToClient()->GetItemIDAt(12) == 10652 && GetLevel() > 46)
			epic = 280;
		if (epic > skill)
			skill = epic;
		return skill / 15 + 3;
	}

	static uint8 mnk_dmg[] = { 99,
		4, 4, 4, 4, 5, 5, 5, 5, 5, 6,           // 1-10
		6, 6, 6, 6, 7, 7, 7, 7, 7, 8,           // 11-20
		8, 8, 8, 8, 9, 9, 9, 9, 9, 10,          // 21-30
		10, 10, 10, 10, 11, 11, 11, 11, 11, 12, // 31-40
		12, 12, 12, 12, 13, 13, 13, 13, 13, 14, // 41-50
		14, 14, 14, 14, 14, 14, 14, 14, 14, 14, // 51-60
		14, 14 };                                // 61-62
	static uint8 bst_dmg[] = { 99,
		4, 4, 4, 4, 4, 5, 5, 5, 5, 5,        // 1-10
		5, 6, 6, 6, 6, 6, 6, 7, 7, 7,        // 11-20
		7, 7, 7, 8, 8, 8, 8, 8, 8, 9,        // 21-30
		9, 9, 9, 9, 9, 10, 10, 10, 10, 10,   // 31-40
		10, 11, 11, 11, 11, 11, 11, 12, 12 }; // 41-49
	if (GetClass() == MONK) {
		if (IsClient() && CastToClient()->GetItemIDAt(12) == 10652 && GetLevel() > 50)
			return 9;
		if (level > 62)
			return 15;
		return mnk_dmg[level];
	}
	else if (GetClass() == BEASTLORD) {
		if (level > 49)
			return 13;
		return bst_dmg[level];
	}
	return 2;

}

int Mob::GetHandToHandDelay(void)
{
	if (RuleB(Combat, UseRevampHandToHand)) {
		// everyone uses this in the revamp!
		int skill = GetSkill(EQ::skills::SkillHandtoHand);
		int epic = 0;
		int iksar = 0;
		if (IsClient() && CastToClient()->GetItemIDAt(12) == 10652 && GetLevel() > 46)
			epic = 280;
		else if (GetRace() == IKSAR)
			iksar = 1;
		if (epic > skill)
			skill = epic;
		return iksar - skill / 21 + 38;
	}
	int delay = 35;
	static uint8 mnk_hum_delay[] = { 99,
		35, 35, 35, 35, 35, 35, 35, 35, 35, 35, // 1-10
		35, 35, 35, 35, 35, 35, 35, 35, 35, 35, // 11-20
		35, 35, 35, 35, 35, 35, 35, 34, 34, 34, // 21-30
		34, 33, 33, 33, 33, 32, 32, 32, 32, 31, // 31-40
		31, 31, 31, 30, 30, 30, 30, 29, 29, 29, // 41-50
		29, 28, 28, 28, 28, 27, 27, 27, 27, 26, // 51-60
		24, 22 };								// 61-62
	static uint8 mnk_iks_delay[] = { 99,
		35, 35, 35, 35, 35, 35, 35, 35, 35, 35, // 1-10
		35, 35, 35, 35, 35, 35, 35, 35, 35, 35, // 11-20
		35, 35, 35, 35, 35, 35, 35, 35, 35, 34, // 21-30
		34, 34, 34, 34, 34, 33, 33, 33, 33, 33, // 31-40
		33, 32, 32, 32, 32, 32, 32, 31, 31, 31, // 41-50
		31, 31, 31, 30, 30, 30, 30, 30, 30, 29, // 51-60
		25, 23 };								// 61-62
	static uint8 bst_delay[] = { 99,
		35, 35, 35, 35, 35, 35, 35, 35, 35, 35, // 1-10
		35, 35, 35, 35, 35, 35, 35, 35, 35, 35, // 11-20
		35, 35, 35, 35, 35, 35, 35, 35, 34, 34, // 21-30
		34, 34, 34, 33, 33, 33, 33, 33, 32, 32, // 31-40
		32, 32, 32, 31, 31, 31, 31, 31, 30, 30, // 41-50
		30, 30, 30, 29, 29, 29, 29, 29, 28, 28, // 51-60
		28, 28, 28, 27, 27, 27, 27, 27, 26, 26, // 61-70
		26, 26, 26 };                            // 71-73

	if (GetClass() == MONK) {
		// Have a look to see if we have epic fists on
		if (IsClient() && CastToClient()->GetItemIDAt(12) == 10652 && GetLevel() > 50)
			return 16;
		int level = GetLevel();
		if (level > 62)
			return GetRace() == IKSAR ? 21 : 20;

		return GetRace() == IKSAR ? mnk_iks_delay[level] : mnk_hum_delay[level];
	}
	else if (GetClass() == BEASTLORD) {
		int level = GetLevel();
		if (level > 73)
			return 25;
		return bst_delay[level];
	}
	return 35;
}

int32 Mob::ReduceDamage(int32 damage)
{
	if (damage <= 0)
		return damage;

	int32 slot = -1;
	bool DisableMeleeRune = false;

	if (spellbonuses.NegateAttacks[0]) {
		slot = spellbonuses.NegateAttacks[1];
		if (slot >= 0) {
			if (--buffs[slot].numhits == 0) {

				if (!TryFadeEffect(slot))
					BuffFadeBySlot(slot, true);
			}

			if (spellbonuses.NegateAttacks[2] && (damage > spellbonuses.NegateAttacks[2]))
				damage -= spellbonuses.NegateAttacks[2];
			else
				return DMG_RUNE;
		}
	}

	//Only mitigate if damage is above the minimium specified.
	if (spellbonuses.MeleeThresholdGuard[0]) {
		slot = spellbonuses.MeleeThresholdGuard[1];

		if (slot >= 0 && (damage > spellbonuses.MeleeThresholdGuard[2]))
		{
			DisableMeleeRune = true;
			int damage_to_reduce = damage * spellbonuses.MeleeThresholdGuard[0] / 100;
			if (damage_to_reduce >= buffs[slot].melee_rune)
			{
				LogSpells("Mob::ReduceDamage SE_MeleeThresholdGuard [{}] damage negated, [{}] damage remaining, fading buff", damage_to_reduce, buffs[slot].melee_rune);
				damage -= buffs[slot].melee_rune;
				if (!TryFadeEffect(slot))
					BuffFadeBySlot(slot);
			}
			else
			{
				LogSpells("Mob::ReduceDamage SE_MeleeThresholdGuard [{}] damage negated, [{}] damage remaining", damage_to_reduce, buffs[slot].melee_rune);
				buffs[slot].melee_rune = (buffs[slot].melee_rune - damage_to_reduce);
				damage -= damage_to_reduce;
			}
		}
	}

	if (spellbonuses.MitigateMeleeRune[0] && !DisableMeleeRune) {
		slot = spellbonuses.MitigateMeleeRune[1];
		if (slot >= 0)
		{
			int damage_to_reduce = damage * spellbonuses.MitigateMeleeRune[0] / 100;

			if (spellbonuses.MitigateMeleeRune[2] && (damage_to_reduce > spellbonuses.MitigateMeleeRune[2]))
				damage_to_reduce = spellbonuses.MitigateMeleeRune[2];

			if (spellbonuses.MitigateMeleeRune[3] && (damage_to_reduce >= buffs[slot].melee_rune))
			{
				LogSpells("Mob::ReduceDamage SE_MitigateMeleeDamage [{}] damage negated, [{}] damage remaining, fading buff", damage_to_reduce, buffs[slot].melee_rune);
				damage -= buffs[slot].melee_rune;
				if (!TryFadeEffect(slot))
					BuffFadeBySlot(slot);
			}
			else
			{
				LogSpells("Mob::ReduceDamage SE_MitigateMeleeDamage [{}] damage negated, [{}] damage remaining", damage_to_reduce, buffs[slot].melee_rune);

				if (spellbonuses.MitigateMeleeRune[3])
					buffs[slot].melee_rune = (buffs[slot].melee_rune - damage_to_reduce);

				damage -= damage_to_reduce;
			}
		}
	}

	if (damage < 1)
		return DMG_RUNE;

	if (spellbonuses.MeleeRune[0] && spellbonuses.MeleeRune[1] >= 0)
		damage = RuneAbsorb(damage, SE_Rune);

	if (damage < 1)
		return DMG_RUNE;

	return(damage);
}

int32 Mob::AffectMagicalDamage(int32 damage, uint16 spell_id, const bool iBuffTic, Mob* attacker)
{
	if (damage <= 0)
		return damage;

	bool DisableSpellRune = false;
	int32 slot = -1;

	// See if we block the spell outright first
	if (!iBuffTic && spellbonuses.NegateAttacks[0]) {
		slot = spellbonuses.NegateAttacks[1];
		if (slot >= 0) {
			if (--buffs[slot].numhits == 0) {

				if (!TryFadeEffect(slot))
					BuffFadeBySlot(slot, true);
			}

			if (spellbonuses.NegateAttacks[2] && (damage > spellbonuses.NegateAttacks[2]))
				damage -= spellbonuses.NegateAttacks[2];
			else
				return 0;
		}
	}

	// If this is a DoT, use DoT Shielding...
	if (iBuffTic) {
		damage -= (damage * itembonuses.DoTShielding / 100);

		if (spellbonuses.MitigateDotRune[0]) {
			slot = spellbonuses.MitigateDotRune[1];
			if (slot >= 0)
			{
				int damage_to_reduce = damage * spellbonuses.MitigateDotRune[0] / 100;

				if (spellbonuses.MitigateDotRune[2] && (damage_to_reduce > spellbonuses.MitigateDotRune[2]))
					damage_to_reduce = spellbonuses.MitigateDotRune[2];

				if (spellbonuses.MitigateDotRune[3] && (damage_to_reduce >= buffs[slot].dot_rune))
				{
					damage -= buffs[slot].dot_rune;
					if (!TryFadeEffect(slot))
						BuffFadeBySlot(slot);
				}
				else
				{
					if (spellbonuses.MitigateDotRune[3])
						buffs[slot].dot_rune = (buffs[slot].dot_rune - damage_to_reduce);

					damage -= damage_to_reduce;
				}
			}
		}
	}

	// This must be a DD then so lets apply Spell Shielding and runes.
	else
	{
		// Reduce damage by the Spell Shielding first so that the runes don't take the raw damage.
		damage -= (damage * itembonuses.SpellShield / 100);

		//Only mitigate if damage is above the minimium specified.
		if (spellbonuses.SpellThresholdGuard[0]) {
			slot = spellbonuses.SpellThresholdGuard[1];

			if (slot >= 0 && (damage > spellbonuses.MeleeThresholdGuard[2]))
			{
				DisableSpellRune = true;
				int damage_to_reduce = damage * spellbonuses.SpellThresholdGuard[0] / 100;
				if (damage_to_reduce >= buffs[slot].magic_rune)
				{
					damage -= buffs[slot].magic_rune;
					if (!TryFadeEffect(slot))
						BuffFadeBySlot(slot);
				}
				else
				{
					buffs[slot].melee_rune = (buffs[slot].magic_rune - damage_to_reduce);
					damage -= damage_to_reduce;
				}
			}
		}

		// Do runes now.
		if (spellbonuses.MitigateSpellRune[0] && !DisableSpellRune) {
			slot = spellbonuses.MitigateSpellRune[1];
			if (slot >= 0)
			{
				int damage_to_reduce = damage * spellbonuses.MitigateSpellRune[0] / 100;

				if (spellbonuses.MitigateSpellRune[2] && (damage_to_reduce > spellbonuses.MitigateSpellRune[2]))
					damage_to_reduce = spellbonuses.MitigateSpellRune[2];

				if (spellbonuses.MitigateSpellRune[3] && (damage_to_reduce >= buffs[slot].magic_rune))
				{
					LogSpells("Mob::ReduceDamage SE_MitigateSpellDamage [{}] damage negated, [{}] damage remaining, fading buff", damage_to_reduce, buffs[slot].magic_rune);
					damage -= buffs[slot].magic_rune;
					if (!TryFadeEffect(slot))
						BuffFadeBySlot(slot);
				}
				else
				{
					LogSpells("Mob::ReduceDamage SE_MitigateMeleeDamage [{}] damage negated, [{}] damage remaining", damage_to_reduce, buffs[slot].magic_rune);

					if (spellbonuses.MitigateSpellRune[3])
						buffs[slot].magic_rune = (buffs[slot].magic_rune - damage_to_reduce);

					damage -= damage_to_reduce;
				}
			}
		}

		if (damage < 1)
			return 0;

		//Regular runes absorb spell damage (except dots) - Confirmed on live.
		if (spellbonuses.MeleeRune[0] && spellbonuses.MeleeRune[1] >= 0)
			damage = RuneAbsorb(damage, SE_Rune);

		if (spellbonuses.AbsorbMagicAtt[0] && spellbonuses.AbsorbMagicAtt[1] >= 0)
			damage = RuneAbsorb(damage, SE_AbsorbMagicAtt);

		if (damage < 1)
			return 0;
	}
	return damage;
}

int32 Mob::ReduceAllDamage(int32 damage)
{
	if (damage <= 0)
		return damage;

	if (spellbonuses.ManaAbsorbPercentDamage[0]) {
		int32 mana_reduced = damage * spellbonuses.ManaAbsorbPercentDamage[0] / 100;
		if (GetMana() >= mana_reduced) {
			damage -= mana_reduced;
			SetMana(GetMana() - mana_reduced);
			TryTriggerOnValueAmount(false, true);
		}
	}

	CheckNumHitsRemaining(NumHit::IncomingDamage);

	return(damage);
}

bool Mob::HasProcs() const
{
	for (int i = 0; i < MAX_PROCS; i++)
		if (PermaProcs[i].spellID != SPELL_UNKNOWN || SpellProcs[i].spellID != SPELL_UNKNOWN)
			return true;
	return false;
}

bool Mob::HasDefensiveProcs() const
{
	for (int i = 0; i < MAX_PROCS; i++)
		if (DefensiveProcs[i].spellID != SPELL_UNKNOWN)
			return true;
	return false;
}

bool Mob::HasSkillProcs() const
{

	for (int i = 0; i < MAX_SKILL_PROCS; i++) {
		if (spellbonuses.SkillProc[i] || itembonuses.SkillProc[i] || aabonuses.SkillProc[i])
			return true;
	}
	return false;
}

bool Mob::HasSkillProcSuccess() const
{
	for (int i = 0; i < MAX_SKILL_PROCS; i++) {
		if (spellbonuses.SkillProcSuccess[i] || itembonuses.SkillProcSuccess[i] || aabonuses.SkillProcSuccess[i])
			return true;
	}
	return false;
}

bool Mob::HasRangedProcs() const
{
	for (int i = 0; i < MAX_PROCS; i++)
		if (RangedProcs[i].spellID != SPELL_UNKNOWN)
			return true;
	return false;
}

bool Client::CheckDoubleAttack()
{
	int chance = 0;
	int skill = GetSkill(EQ::skills::SkillDoubleAttack);
	//Check for bonuses that give you a double attack chance regardless of skill (ie Bestial Frenzy/Harmonious Attack AA)
	int bonusGiveDA = aabonuses.GiveDoubleAttack + spellbonuses.GiveDoubleAttack + itembonuses.GiveDoubleAttack;
	if (skill > 0)
		chance = skill + GetLevel();
	else if (!bonusGiveDA)
		return false;

	if (bonusGiveDA)
		chance += bonusGiveDA / 100.0f * 500; // convert to skill value
	int per_inc = aabonuses.DoubleAttackChance + spellbonuses.DoubleAttackChance + itembonuses.DoubleAttackChance;
	if (per_inc)
		chance += chance * per_inc / 100;

	return zone->random.Int(1, 500) <= chance;
}

// Admittedly these parses were short, but this check worked for 3 toons across multiple levels
// with varying triple attack skill (1-3% error at least)
bool Client::CheckTripleAttack()
{
	uint32 triproll = zone->random.Int(1, 20);
	if (triproll > 15)
		return true;
	else
		return false;
	/* Check is in CanThisClassTripleAttack()
	if (GetClass() == 1 && GetLevel() >= 60)
	{
		uint32 triproll = zone->random.Int(1, 20);
		if(triproll == 20)
		{
			return true;
		}
	}
	else
		return false;
/*	// Later Implementation
	int chance = GetSkill(EQ::skills::SkillTripleAttack);
	if (chance < 1)
		return false;

	int inc = aabonuses.TripleAttackChance + spellbonuses.TripleAttackChance + itembonuses.TripleAttackChance;
	chance = static_cast<int>(chance * (1 + inc / 100.0f));
	chance = (chance * 100) / (chance + 800);

	return zone->random.Int(1, 100) <= chance;
*/
}

bool Client::CheckDoubleRangedAttack() {
	int32 chance = spellbonuses.DoubleRangedAttack + itembonuses.DoubleRangedAttack + aabonuses.DoubleRangedAttack;

	if (chance && zone->random.Roll(chance))
		return true;

	return false;
}

bool Mob::CheckDoubleAttack()
{
	// Not 100% certain pets follow this or if it's just from pets not always
	// having the same skills as most mobs
	int chance = GetSkill(EQ::skills::SkillDoubleAttack);
	if (GetLevel() > 35)
		chance += GetLevel();

	int per_inc = aabonuses.DoubleAttackChance + spellbonuses.DoubleAttackChance + itembonuses.DoubleAttackChance;
	if (per_inc)
		chance += chance * per_inc / 100;

	return zone->random.Int(1, 500) <= chance;
}

void Mob::CommonDamage(Mob* attacker, int &damage, const uint16 spell_id, const EQ::skills::SkillType skill_used, bool &avoidable, const int8 buffslot, const bool iBuffTic, eSpecialAttacks special)
{
	// This method is called with skill_used=ABJURE for Damage Shield damage.
	bool FromDamageShield = (skill_used == EQ::skills::SkillAbjuration);
	bool ignore_invul = false;
	if (IsValidSpell(spell_id))
		ignore_invul = spell_id == 982 || spells[spell_id].cast_not_standing; // cazic touch

	if (!ignore_invul && (GetInvul() || DivineAura())) {
		LogCombat("Avoiding [{}] damage due to invulnerability", damage);
		damage = DMG_INVULNERABLE;
	}

	// this should actually happen MUCH sooner, need to investigate though -- good enough for now
	if ((skill_used == EQ::skills::SkillArchery || skill_used == EQ::skills::SkillThrowing) && GetSpecialAbility(IMMUNE_RANGED_ATTACKS)) {
		LogCombat("Avoiding [{}] damage due to IMMUNE_RANGED_ATTACKS", damage);
		damage = DMG_INVULNERABLE;
	}

	if (spell_id != SPELL_UNKNOWN || attacker == nullptr)
		avoidable = false;

	// only apply DS if physical damage (no spell damage)
	// damage shield calls this function with spell_id set, so its unavoidable
	if (attacker && damage > 0 && spell_id == SPELL_UNKNOWN && skill_used != EQ::skills::SkillArchery && skill_used != EQ::skills::SkillThrowing) {
		DamageShield(attacker);
	}

	if (spell_id == SPELL_UNKNOWN && skill_used) {
		CheckNumHitsRemaining(NumHit::IncomingHitAttempts);

		if (attacker)
			attacker->CheckNumHitsRemaining(NumHit::OutgoingHitAttempts);
	}

	if (attacker) {
		if (attacker->IsClient()) {
			if (!RuleB(Combat, EXPFromDmgShield)) {
				// Damage shield damage shouldn't count towards who gets EXP
				if (!attacker->CastToClient()->GetFeigned() && !FromDamageShield)
					AddToHateList(attacker, 0, damage, true, false, iBuffTic, spell_id);
			}
			else {
				if (!attacker->CastToClient()->GetFeigned())
					AddToHateList(attacker, 0, damage, true, false, iBuffTic, spell_id);
			}
		}
		else
			AddToHateList(attacker, 0, damage, true, false, iBuffTic, spell_id);


		if (attacker->IsClient() && attacker->CastToClient()->IsLD())
			damage = DMG_INVULNERABLE;

		if (RuleI(World, MaxPercentDamagePerHit) < 100)
		{
			if (IsClient() && attacker->IsClient() && !attacker->CastToClient()->GetGM() && spell_id != 32767)
			{
				int maxpvpdmg = GetMaxHP() * RuleI(World, MaxPercentDamagePerHit) / 100;
				if (damage > maxpvpdmg)
					damage = maxpvpdmg;
			}
		}
	}
	
	Log(Logs::General, Logs::AA, "Final Damage Processing damage: %d", damage);

	if (damage > 0) {
		if (IsClient())
		{
			if (CastToClient()->GetFeigned() && !iBuffTic)
				CastToClient()->SetFeigned(false);
			if ((attacker->IsClient() || (attacker && attacker->IsPet() && attacker->GetOwner()->IsClient())) && attacker != this)
				CastToClient()->PlayerDmg();
		}
		//if there is some damage being done and theres an attacker involved
		if (attacker) {
			// if spell is lifetap add hp to the caster
			if (spell_id != SPELL_UNKNOWN && IsLifetapSpell(spell_id)) {
				int healed = damage;

				healed = attacker->GetActSpellHealing(spell_id, healed);
				LogCombat("Applying lifetap heal of [{}] to [{}]", healed, attacker->GetName());
				attacker->HealDamage(healed);

				//we used to do a message to the client, but its gone now.
				// emote goes with every one ... even npcs
				entity_list.MessageClose(this, true, RuleI(Range, SpellMessages), Chat::Emote, "%s beams a smile at %s", attacker->GetCleanName(), this->GetCleanName());
			}
		}	//end `if there is some damage being done and theres anattacker person involved`

        if (shielder[0].shielder_id && spell_id == SPELL_UNKNOWN) {
            Client* shielder_client = entity_list.GetMob(shielder[0].shielder_id)->CastToClient();
            if (shielder_client) {
                float dmg_mod = (75. - shielder[0].shielder_bonus) / 100.;
                if (dmg_mod < 0.5)
                    dmg_mod = 0.5;

                int32 shielder_dmg = (int32) (damage*dmg_mod);
                shielder_client->Damage(attacker, shielder_dmg, spell_id, skill_used, avoidable, buffslot, iBuffTic, special);
                damage = damage / 2;
            }
        }

		Mob *pet = GetPet();
		// pets that have GHold will never automatically add NPCs
		// pets that have Hold and no Focus will add NPCs if they're engaged
		// pets that have Hold and Focus will not add NPCs
		if (pet && !pet->IsFamiliar() && !pet->GetSpecialAbility(IMMUNE_AGGRO) && !pet->IsEngaged() && attacker && attacker != this && !attacker->IsCorpse() && !pet->IsGHeld() && !attacker->IsTrap())
		{
			if (!pet->IsHeld() && pet->GetOwner()->IsClient() && !pet->GetOwner()->CastToClient()->GetFeigned()) {
				Log(Logs::Detail, Logs::Aggro, "Sending pet %s into battle due to attack.", pet->GetName());
				pet->AddToHateList(attacker, 1, 0, true, false, false, spell_id);
				pet->SetTarget(attacker);
				MessageString(Chat::NPCQuestSay, PET_ATTACKING, pet->GetCleanName(), attacker->GetCleanName());
			}
		}

		//see if any runes want to reduce this damage
		if (spell_id == SPELL_UNKNOWN) {
			damage = ReduceDamage(damage);
			LogCombat("Melee Damage reduced to [{}]", damage);
			damage = ReduceAllDamage(damage);
			TryTriggerThreshHold(damage, SE_TriggerMeleeThreshold, attacker);

			if (skill_used)
				CheckNumHitsRemaining(NumHit::IncomingHitSuccess);

		}
		else {
			int32 origdmg = damage;
			damage = AffectMagicalDamage(damage, spell_id, iBuffTic, attacker);
			if (origdmg != damage && attacker && attacker->IsClient()) {
				if (attacker->CastToClient()->GetFilter(FilterDamageShields) != FilterHide)
					attacker->Message(Chat::Yellow, "The Spellshield absorbed %d of %d points of damage", origdmg - damage, origdmg);
			}
			if (damage == 0 && attacker && origdmg != damage && IsClient()) {
				//Kayen: Probably need to add a filter for this - Not sure if this msg is correct but there should be a message for spell negate/runes.
				Message(263, "%s tries to cast on YOU, but YOUR magical skin absorbs the spell.", attacker->GetCleanName());
			}
			damage = ReduceAllDamage(damage);
			TryTriggerThreshHold(damage, SE_TriggerSpellThreshold, attacker);
		}

		if (IsClient() && CastToClient()->sneaking) {
			CastToClient()->sneaking = false;
			SendAppearancePacket(AT_Sneak, 0);
		}
		if (attacker && attacker->IsClient() && attacker->CastToClient()->sneaking) {
			attacker->CastToClient()->sneaking = false;
			attacker->SendAppearancePacket(AT_Sneak, 0);
		}

		//final damage has been determined.
		LogHPUpdate("GetHP() [{}], damage [{}], SetHP [{}]", GetHP(), damage, GetHP() - damage);
		SetHP(GetHP() - damage);

		if (HasDied()) {
			bool IsSaved = false;

			if (TryDivineSave())
				IsSaved = true;

			if (!IsSaved && !TrySpellOnDeath()) {
				Log(Logs::Detail, Logs::Combat, "We dead.");
				/*
				if (attacker && IsClient() && damage > 0) {
					this->CastToClient()->Accumulate(attacker->GetCleanName(), damage);
				}
				if(IsClient() && this->CastToClient()->have_stats) {
					this->CastToClient()->SaveStats(attacker->GetCleanName(), damage);
				}
				*/
				SetHP(-500);
				SendHPUpdate();

				if (IsClient() && attacker == this && buffslot >= 0 && buffslot <= 14 && buffs[buffslot].client && strcmp(GetCleanName(), buffs[buffslot].caster_name) != 0)
				{
					size_t namelength = strlen(buffs[buffslot].caster_name);
					std::string killer(buffs[buffslot].caster_name, namelength);
					LogDebug("CZD Kill - Name: %s - Length: %u", killer.c_str(), namelength);
					CastToClient()->SetPVPKill(killer);
				}
				if (Death(attacker, damage, spell_id, skill_used)) {
					return;
				}
			}
		}
		else {
			if (GetHPRatio() < 16)
				TryDeathSave();
		}

		TryTriggerOnValueAmount(true);

		//fade mez if we are mezzed
		if (IsMezzed() && attacker) {
			LogCombat("Breaking mez due to attack");
			entity_list.MessageCloseString(
				this, /* Sender */
				true,  /* Skip Sender */
				RuleI(Range, SpellMessages),
				Chat::SpellWornOff, /* 284 */
				HAS_BEEN_AWAKENED, // %1 has been awakened by %2.
				GetCleanName(), /* Message1 */
				attacker->GetCleanName() /* Message2 */
			);
			BuffFadeByEffect(SE_Mez);
		}

		// broken up for readability
		// This is based on what the client is doing
		// We had a bunch of stuff like BaseImmunityLevel checks, which I think is suppose to just be for spells
		// This is missing some merc checks, but those mostly just skipped the spell bonuses I think ...
		bool can_stun = false;
		int stunbash_chance = 0; // bonus
		if (attacker) {
			if (skill_used == EQ::skills::SkillBash) {
				can_stun = true;
				if (attacker->IsClient())
					stunbash_chance = attacker->spellbonuses.StunBashChance +
					attacker->itembonuses.StunBashChance +
					attacker->aabonuses.StunBashChance;
			}
			else if (skill_used == EQ::skills::SkillKick &&
				attacker->GetLevel() >= 50 && attacker->GetClass() == WARRIOR) {
				can_stun = true;
				stunbash_chance = attacker->spellbonuses.StunBashChance +
					attacker->itembonuses.StunBashChance +
					attacker->aabonuses.StunBashChance;
			}

			if ((GetBaseRace() == OGRE || GetBaseRace() == OGGOK_CITIZEN) &&
				!attacker->BehindMob(this, attacker->GetX(), attacker->GetY()))
				can_stun = false;
			if (GetSpecialAbility(UNSTUNABLE))
				can_stun = false;
		}
		if (can_stun) {
			int bashsave_roll = zone->random.Int(0, 100);
			if (skill_used == EQ::skills::SkillBash)
				InterruptSpell();
			//if (bashsave_roll > 98 || bashsave_roll > (55 - stunbash_chance)) { era change
			if (bashsave_roll > 50) {
				// did stun -- roll other resists
				// SE_FrontalStunResist description says any angle now a days
				int stun_resist2 = spellbonuses.FrontalStunResist + itembonuses.FrontalStunResist +
					aabonuses.FrontalStunResist;
				if (zone->random.Int(1, 100) > stun_resist2) {
					// stun resist 2 failed
					// time to check SE_StunResist and mod2 stun resist
					int stun_resist =
						spellbonuses.StunResist + itembonuses.StunResist + aabonuses.StunResist;
					/* era change
					if (zone->random.Int(0, 100) >= stun_resist || skill_used == EQ::skills::SkillBash) { // landed Bash guarantees stun
					// did stun
					// nothing else to check!
					Stun(2000); // straight 2 seconds every time
					}
					else {
						// stun resist passed!
						if (IsClient())
							MessageString(Chat::Stun, SHAKE_OFF_STUN);
					}
					*/
					if (!(GetBaseRace() == OGRE && !attacker->BehindMob(this, attacker->GetX(), attacker->GetY())))
						Stun(2000);
				}
				else {
					// stun resist 2 passed!
					if (IsClient())
						MessageString(Chat::Stun, AVOID_STUNNING_BLOW);
				}
			}

			else {
				// main stun failed -- extra interrupt roll
				if (IsCasting() &&
					!EQ::ValueWithin(casting_spell_id, 859, 1023)) // these spells are excluded
																	  // 90% chance >< -- stun immune won't reach this branch though :(
					if (zone->random.Int(0, 9) > 1)
						InterruptSpell();
			}
		}

		if (spell_id != SPELL_UNKNOWN && !iBuffTic) {
			//see if root will break
			if (IsRooted() && !FromDamageShield)  // neotoyko: only spells cancel root
				TryRootFadeByDamage(buffslot, attacker);
			if (GetSnaredAmount() > 0 && !FromDamageShield && IsClient() && attacker->IsClient())
				TrySnareFadeByDamage(attacker);
		}
		else if (spell_id == SPELL_UNKNOWN)
		{
			//increment chances of interrupting
			if (IsCasting()) { //shouldnt interrupt on regular spell damage
				attacked_count++;
				LogCombat("Melee attack while casting. Attack count [{}]", attacked_count);
			}
		}

		//send an HP update if we are hurt
		if (GetHP() < GetMaxHP())
			SendHPUpdate(!iBuffTic); // the OP_Damage actually updates the client in these cases, so we skip the HP update for them
	}//end `if damage was done`

	//send damage packet...
	if (!iBuffTic) { //buff ticks do not send damage, instead they just call SendHPUpdate(), which is done above
		auto outapp = new EQApplicationPacket(OP_Damage, sizeof(CombatDamage_Struct));
		CombatDamage_Struct* a = (CombatDamage_Struct*)outapp->pBuffer;
		a->target = GetID();
		if (attacker == nullptr)
			a->source = 0;
		else if (attacker->IsClient() && attacker->CastToClient()->GMHideMe())
			a->source = 0;
		else
			a->source = attacker->GetID();
		a->type = SkillDamageTypes[skill_used]; // was 0x1c
		a->damage = damage;
		a->spellid = spell_id;
		if (special == eSpecialAttacks::AERampage)
			a->special = 1;
		else if (special == eSpecialAttacks::Rampage)
			a->special = 2;
		else
			a->special = 0;
		a->hit_heading = attacker ? attacker->GetHeading() : 0.0f;
		if (RuleB(Combat, MeleePush) && damage > 0 && !IsRooted() &&
			(IsClient() || zone->random.Roll(RuleI(Combat, MeleePushChance))) && spell_id != 940) { //disable push for Manastone
			a->force = EQ::skills::GetSkillMeleePushForce(skill_used);
			if (IsNPC()) {
				if (attacker->IsNPC())
					a->force *= 0.10f; // 2013 change that disabled NPC vs NPC push
				else
					a->force *= RuleR(Combat, NPCPushMultiplier); // force against NPCs is divided by 10 I guess? ex bash is 0.3, parsed 0.03 against an NPC
				if (ForcedMovement == 0 && a->force != 0.0f && position_update_melee_push_timer.Check()) {
					m_Delta.x += a->force * g_Math.FastSin(a->hit_heading);
					m_Delta.y += a->force * g_Math.FastCos(a->hit_heading);
					ForcedMovement = 3;
				}
			}
			if (IsClient() && attacker->IsClient())
			{
				a->force *= RuleR(Combat, PVPPushMultiplier);
			}
		}

		//Note: if players can become pets, they will not receive damage messages of their own
		//this was done to simplify the code here (since we can only effectively skip one mob on queue)
		eqFilterType filter;
		Mob *skip = attacker;
		if (attacker && attacker->GetOwnerID()) {
			//attacker is a pet, let pet owners see their pet's damage
			Mob* owner = attacker->GetOwner();
			if (owner && owner->IsClient()) {
				if (((spell_id != SPELL_UNKNOWN) || (FromDamageShield)) && damage > 0) {
					//special crap for spell damage, looks hackish to me
					char val1[20] = { 0 };
					owner->MessageString(Chat::NonMelee, OTHER_HIT_NONMELEE, GetCleanName(), ConvertArray(damage, val1));
				}
				else {
					if (damage > 0) {
						if (spell_id != SPELL_UNKNOWN)
							filter = iBuffTic ? FilterDOT : FilterSpellDamage;
						else
							filter = FilterPetHits;
					}
					else if (damage == -5)
						filter = FilterNone;	//cant filter invulnerable
					else
						filter = FilterPetMisses;

					if (!FromDamageShield)
						owner->CastToClient()->QueuePacket(outapp, true, CLIENT_CONNECTED, filter);
				}
			}
			skip = owner;
		}
		else {
			//attacker is not a pet, send to the attacker

			//if the attacker is a client, try them with the correct filter
			if (attacker && attacker->IsClient()) {
				if ((spell_id != SPELL_UNKNOWN || FromDamageShield) && damage > 0) {
					//special crap for spell damage, looks hackish to me
					char val1[20] = { 0 };
					if (FromDamageShield) {
						if (attacker->CastToClient()->GetFilter(FilterDamageShields) != FilterHide)
							attacker->MessageString(Chat::DamageShield, OTHER_HIT_NONMELEE, GetCleanName(), ConvertArray(damage, val1));
					}
					else {
						entity_list.MessageCloseString(
							this, /* Sender */
							true, /* Skip Sender */
							RuleI(Range, SpellMessages),
							Chat::NonMelee, /* 283 */
							HIT_NON_MELEE, /* %1 hit %2 for %3 points of non-melee damage. */
							attacker->GetCleanName(), /* Message1 */
							GetCleanName(), /* Message2 */
							ConvertArray(damage, val1) /* Message3 */
						);
					}
				}
				else {
					if (damage > 0) {
						if (spell_id != SPELL_UNKNOWN)
							filter = iBuffTic ? FilterDOT : FilterSpellDamage;
						else
							filter = FilterNone;	//cant filter our own hits
					}
					else if (damage == -5)
						filter = FilterNone;	//cant filter invulnerable
					else
						filter = FilterMyMisses;

					attacker->CastToClient()->QueuePacket(outapp, true, CLIENT_CONNECTED, filter);
				}
			}
			skip = attacker;
		}

		//send damage to all clients around except the specified skip mob (attacker or the attacker's owner) and ourself
		if (damage > 0) {
			if (spell_id != SPELL_UNKNOWN)
				filter = iBuffTic ? FilterDOT : FilterSpellDamage;
			else
				filter = FilterOthersHit;
		}
		else if (damage == -5)
			filter = FilterNone;	//cant filter invulnerable
		else
			filter = FilterOthersMiss;
		//make attacker (the attacker) send the packet so we can skip them and the owner
		//this call will send the packet to `this` as well (using the wrong filter) (will not happen until PC charm works)
		// If this is Damage Shield damage, the correct OP_Damage packets will be sent from Mob::DamageShield, so
		// we don't send them here.
		if (!FromDamageShield) {

			entity_list.QueueCloseClients(
				this, /* Sender */
				outapp, /* packet */
				true, /* Skip Sender */
				RuleI(Range, SpellMessages),
				skip, /* Skip this mob */
				true, /* Packet ACK */
				filter /* eqFilterType filter */
			);

			//send the damage to ourself if we are a client
			if (IsClient()) {
				//I dont think any filters apply to damage affecting us
				CastToClient()->QueuePacket(outapp);
			}
		}

		safe_delete(outapp);
	}
	else {
		//else, it is a buff tic...
		// So we can see our dot dmg like live shows it.
		if (spell_id != SPELL_UNKNOWN && damage > 0 && attacker && attacker != this && attacker->IsClient()) {
			//might filter on (attack_skill>200 && attack_skill<250), but I dont think we need it
			attacker->FilteredMessageString(attacker, Chat::DotDamage, FilterDOT,
				YOUR_HIT_DOT, GetCleanName(), itoa(damage), spells[spell_id].name);

			/* older clients don't have the below String ID, but it will be filtered */
			entity_list.FilteredMessageCloseString(
				attacker, /* Sender */
				true, /* Skip Sender */
				RuleI(Range, SpellMessages),
				Chat::DotDamage, /* Type: 325 */
				FilterDOT, /* FilterType: 19 */
				OTHER_HIT_DOT,  /* MessageFormat: %1 has taken %2 damage from %3 by %4. */
				GetCleanName(), /* Message1 */
				itoa(damage), /* Message2 */
				attacker->GetCleanName(), /* Message3 */
				spells[spell_id].name /* Message4 */
			);
		}
	} //end packet sending
}

void Mob::HealDamage(uint32 amount, Mob *caster, uint16 spell_id)
{
	int32 maxhp = GetMaxHP();
	int32 curhp = GetHP();
	uint32 acthealed = 0;

	if (amount > (maxhp - curhp))
		acthealed = (maxhp - curhp);
	else
		acthealed = amount;

	if (acthealed > 100) {
		if (caster) {
			if (IsBuffSpell(spell_id)) { // hots
										 // message to caster
				if (caster->IsClient() && caster == this) {
					if (caster->CastToClient()->ClientVersionBit() & EQ::versions::maskSoFAndLater)
						FilteredMessageString(caster, Chat::NonMelee, FilterHealOverTime,
							HOT_HEAL_SELF, itoa(acthealed), spells[spell_id].name);
					else
						FilteredMessageString(caster, Chat::NonMelee, FilterHealOverTime,
							YOU_HEALED, GetCleanName(), itoa(acthealed));
				}
				else if (caster->IsClient() && caster != this) {
					if (caster->CastToClient()->ClientVersionBit() & EQ::versions::maskSoFAndLater)
						caster->FilteredMessageString(caster, Chat::NonMelee, FilterHealOverTime,
							HOT_HEAL_OTHER, GetCleanName(), itoa(acthealed),
							spells[spell_id].name);
					else
						caster->FilteredMessageString(caster, Chat::NonMelee, FilterHealOverTime,
							YOU_HEAL, GetCleanName(), itoa(acthealed));
				}
				// message to target
				if (IsClient() && caster != this) {
					if (CastToClient()->ClientVersionBit() & EQ::versions::maskSoFAndLater)
						FilteredMessageString(this, Chat::NonMelee, FilterHealOverTime,
							HOT_HEALED_OTHER, caster->GetCleanName(),
							itoa(acthealed), spells[spell_id].name);
					else
						FilteredMessageString(this, Chat::NonMelee, FilterHealOverTime,
							YOU_HEALED, caster->GetCleanName(), itoa(acthealed));
				}
			}
			else { // normal heals
				FilteredMessageString(caster, Chat::NonMelee, FilterSpellDamage,
					YOU_HEALED, caster->GetCleanName(), itoa(acthealed));
				if (caster != this)
					caster->FilteredMessageString(caster, Chat::NonMelee, FilterSpellDamage,
						YOU_HEAL, GetCleanName(), itoa(acthealed));
			}
		}
		else {
			Message(Chat::NonMelee, "You have been healed for %d points of damage.", acthealed);
		}
	}

	if (curhp < maxhp) {
		if ((curhp + amount) > maxhp)
			curhp = maxhp;
		else
			curhp += amount;
		SetHP(curhp);

		SendHPUpdate();
	}
}

//proc chance includes proc bonus
float Mob::GetProcChances(float ProcBonus, uint16 hand)
{
	int mydex = GetDEX();
	float ProcChance = 0.0f;

	uint32 weapon_speed = GetWeaponSpeedbyHand(hand);

	if (RuleB(Combat, AdjustProcPerMinute)) {
		ProcChance = (static_cast<float>(weapon_speed) *
			RuleR(Combat, AvgProcsPerMinute) / 60000.0f); // compensate for weapon_speed being in ms
		ProcBonus += static_cast<float>(mydex) * RuleR(Combat, ProcPerMinDexContrib);
		ProcChance += ProcChance * ProcBonus / 100.0f;
	}
	else {
		ProcChance = RuleR(Combat, BaseProcChance) +
			static_cast<float>(mydex) / RuleR(Combat, ProcDexDivideBy);
		ProcChance += ProcChance * ProcBonus / 100.0f;
	}

	LogCombat("Proc chance [{}] ([{}] from bonuses)", ProcChance, ProcBonus);
	return ProcChance;
}

float Mob::GetDefensiveProcChances(float &ProcBonus, float &ProcChance, uint16 hand, Mob* on) {

	if (!on)
		return ProcChance;

	int myagi = on->GetAGI();
	ProcBonus = 0;
	ProcChance = 0;

	uint32 weapon_speed = GetWeaponSpeedbyHand(hand);

	ProcChance = (static_cast<float>(weapon_speed) * RuleR(Combat, AvgDefProcsPerMinute) / 60000.0f); // compensate for weapon_speed being in ms
	ProcBonus += static_cast<float>(myagi) * RuleR(Combat, DefProcPerMinAgiContrib) / 100.0f;
	ProcChance = ProcChance + (ProcChance * ProcBonus);

	LogCombat("Defensive Proc chance [{}] ([{}] from bonuses)", ProcChance, ProcBonus);
	return ProcChance;
}

// argument 'weapon' not used
void Mob::TryDefensiveProc(Mob *on, uint16 hand) {

	if (!on) {
		SetTarget(nullptr);
		LogError("A null Mob object was passed to Mob::TryDefensiveProc for evaluation!");
		return;
	}

	if (!HasDefensiveProcs())
		return;

	if (!on->HasDied() && on->GetHP() > 0) {

		float ProcChance, ProcBonus;
		on->GetDefensiveProcChances(ProcBonus, ProcChance, hand, this);

		if (hand != EQ::invslot::slotPrimary)
			ProcChance /= 2;

		int level_penalty = 0;
		int level_diff = GetLevel() - on->GetLevel();
		if (level_diff > 6)//10% penalty per level if > 6 levels over target.
			level_penalty = (level_diff - 6) * 10;

		ProcChance -= ProcChance * level_penalty / 100;

		if (ProcChance < 0)
			return;

		for (int i = 0; i < MAX_PROCS; i++) {
			if (IsValidSpell(DefensiveProcs[i].spellID)) {
				float chance = ProcChance * (static_cast<float>(DefensiveProcs[i].chance) / 100.0f);
				if (zone->random.Roll(chance)) {
					ExecWeaponProc(nullptr, DefensiveProcs[i].spellID, on);
					CheckNumHitsRemaining(NumHit::DefensiveSpellProcs, 0, DefensiveProcs[i].base_spellID);
				}
			}
		}
	}
}

void Mob::TryWeaponProc(const EQ::ItemInstance* weapon_g, Mob *on, uint16 hand) {
	if (!on) {
		SetTarget(nullptr);
		LogError("A null Mob object was passed to Mob::TryWeaponProc for evaluation!");
		return;
	}

	if (!IsAttackAllowed(on) && !on->IsPlayerCorpse()) {
		LogCombat("Preventing procing off of unattackable things");
		return;
	}

	if (DivineAura()) {
		LogCombat("Procs cancelled, Divine Aura is in effect");
		return;
	}

	if (!weapon_g) {
		TrySpellProc(nullptr, (const EQ::ItemData*)nullptr, on);
		return;
	}

	if (!weapon_g->IsClassCommon()) {
		TrySpellProc(nullptr, (const EQ::ItemData*)nullptr, on);
		return;
	}

	// Innate + aug procs from weapons
	// TODO: powersource procs -- powersource procs are on invis augs, so shouldn't need anything extra
	TryWeaponProc(weapon_g, weapon_g->GetItem(), on, hand);
	// Procs from Buffs and AA both melee and range
	TrySpellProc(weapon_g, weapon_g->GetItem(), on, hand);

	return;
}

void Mob::TryWeaponProc(const EQ::ItemInstance *inst, const EQ::ItemData *weapon, Mob *on, uint16 hand)
{

	if (!weapon)
		return;
	uint16 skillinuse = 28;
	int ourlevel = GetLevel();
	float ProcBonus = static_cast<float>(aabonuses.ProcChanceSPA +
		spellbonuses.ProcChanceSPA + itembonuses.ProcChanceSPA);
	ProcBonus += static_cast<float>(itembonuses.ProcChance) / 10.0f; // Combat Effects
	float ProcChance = GetProcChances(ProcBonus, hand);

	if (hand != EQ::invslot::slotPrimary) //Is Archery intened to proc at 50% rate?
		ProcChance /= 2;

	// Try innate proc on weapon
	// We can proc once here, either weapon or one aug
	bool proced = false; // silly bool to prevent augs from going if weapon does
	skillinuse = GetSkillByItemType(weapon->ItemType);
	if (weapon->Proc.Type == EQ::item::ItemEffectCombatProc && IsValidSpell(weapon->Proc.Effect)) {
		float WPC = ProcChance * (100.0f + // Proc chance for this weapon
			static_cast<float>(weapon->ProcRate)) / 100.0f;
		if (zone->random.Roll(WPC)) {	// 255 dex = 0.084 chance of proc. No idea what this number should be really.
			if (weapon->Proc.Level2 > ourlevel) {
				LogCombat("Tried to proc ([{}]), but our level ([{}]) is lower than required ([{}])",
					weapon->Name, ourlevel, weapon->Proc.Level2);
				if (IsPet()) {
					Mob *own = GetOwner();
					if (own)
						own->MessageString(Chat::Red, PROC_PETTOOLOW);
				}
				else {
					MessageString(Chat::Red, PROC_TOOLOW);
				}
			}
			else {
				LogCombat("Attacking weapon ([{}]) successfully procing spell [{}] ([{}] percent chance)", weapon->Name, weapon->Proc.Effect, WPC * 100);
				ExecWeaponProc(inst, weapon->Proc.Effect, on);
				proced = true;
			}
		}
	}
	//If OneProcPerWeapon is not enabled, we reset the try for that weapon regardless of if we procced or not.
	//This is for some servers that may want to have as many procs triggering from weapons as possible in a single round.
	if (!RuleB(Combat, OneProcPerWeapon))
		proced = false;

	if (!proced && inst) {
		for (int r = EQ::invaug::SOCKET_BEGIN; r <= EQ::invaug::SOCKET_END; r++) {
			const EQ::ItemInstance *aug_i = inst->GetAugment(r);
			if (!aug_i) // no aug, try next slot!
				continue;
			const EQ::ItemData *aug = aug_i->GetItem();
			if (!aug)
				continue;

			if (aug->Proc.Type == EQ::item::ItemEffectCombatProc && IsValidSpell(aug->Proc.Effect)) {
				float APC = ProcChance * (100.0f + // Proc chance for this aug
					static_cast<float>(aug->ProcRate)) / 100.0f;
				if (zone->random.Roll(APC)) {
					if (aug->Proc.Level2 > ourlevel) {
						if (IsPet()) {
							Mob *own = GetOwner();
							if (own)
								own->MessageString(Chat::Red, PROC_PETTOOLOW);
						}
						else {
							MessageString(Chat::Red, PROC_TOOLOW);
						}
					}
					else {
						ExecWeaponProc(aug_i, aug->Proc.Effect, on);
						if (RuleB(Combat, OneProcPerWeapon))
							break;
					}
				}
			}
		}
	}
	// TODO: Powersource procs -- powersource procs are from augs so shouldn't need anything extra

	return;
}

void Mob::TrySpellProc(const EQ::ItemInstance *inst, const EQ::ItemData *weapon, Mob *on, uint16 hand)
{
	float ProcBonus = static_cast<float>(spellbonuses.SpellProcChance +
		itembonuses.SpellProcChance + aabonuses.SpellProcChance);
	float ProcChance = 0.0f;
	ProcChance = GetProcChances(ProcBonus, hand) * RuleI(Combat, SpellProcRateModifier) / 100;

	if (hand != EQ::invslot::slotPrimary) //Is Archery intened to proc at 50% rate?
		ProcChance /= 2;

	bool rangedattk = false;
	if (weapon && hand == EQ::invslot::slotRange) {
		if (weapon->ItemType == EQ::item::ItemTypeArrow ||
			weapon->ItemType == EQ::item::ItemTypeLargeThrowing ||
			weapon->ItemType == EQ::item::ItemTypeSmallThrowing ||
			weapon->ItemType == EQ::item::ItemTypeBow) {
			rangedattk = true;
		}
	}

	if (!weapon && hand == EQ::invslot::slotRange && GetSpecialAbility(SPECATK_RANGED_ATK))
		rangedattk = true;

	int16 poison_slot=-1;

	for (uint32 i = 0; i < MAX_PROCS; i++) {
		if (IsPet() && hand != EQ::invslot::slotPrimary) //Pets can only proc spell procs from their primay hand (ie; beastlord pets)
			continue; // If pets ever can proc from off hand, this will need to change

		if (SpellProcs[i].base_spellID == POISON_PROC && 
		    	(!weapon || weapon->ItemType != EQ::item::ItemType1HPiercing))
			continue; // Old school poison will only proc with 1HP equipped.

		// Not ranged
		if (!rangedattk) {
			// Perma procs (AAs)
			if (PermaProcs[i].spellID != SPELL_UNKNOWN) {
				if (zone->random.Roll(PermaProcs[i].chance)) { // TODO: Do these get spell bonus?
					LogCombat("Permanent proc [{}] procing spell [{}] ([{}] percent chance)", i, PermaProcs[i].spellID, PermaProcs[i].chance);
					ExecWeaponProc(nullptr, PermaProcs[i].spellID, on);
				}
				else {
					LogCombat("Permanent proc [{}] failed to proc [{}] ([{}] percent chance)", i, PermaProcs[i].spellID, PermaProcs[i].chance);
				}
			}

			// Spell procs (buffs)
			if (SpellProcs[i].spellID != SPELL_UNKNOWN) {
				if (SpellProcs[i].base_spellID == POISON_PROC) {
					poison_slot=i;					
					continue; // Process the poison proc last per @mackal
				}

				float chance = ProcChance * (static_cast<float>(SpellProcs[i].chance) / 100.0f);
				if (zone->random.Roll(chance)) {
					LogCombat("Spell proc [{}] procing spell [{}] ([{}] percent chance)", i, SpellProcs[i].spellID, chance);
					SendBeginCast(SpellProcs[i].spellID, 0);
					ExecWeaponProc(nullptr, SpellProcs[i].spellID, on, SpellProcs[i].level_override);
					CheckNumHitsRemaining(NumHit::OffensiveSpellProcs, 0,
						SpellProcs[i].base_spellID);
					if (GetClass() == ROGUE) {
						RemoveProcFromWeapon(SpellProcs[i].spellID, false);
						Log(Logs::Detail, Logs::Combat, "Removing proc spell %d from weapon", SpellProcs[i].spellID);
					}
				}
				else {
					LogCombat("Spell proc [{}] failed to proc [{}] ([{}] percent chance)", i, SpellProcs[i].spellID, chance);
				}
			}
		}
		else if (rangedattk) { // ranged only
							   // ranged spell procs (buffs)
			if (RangedProcs[i].spellID != SPELL_UNKNOWN) {
				float chance = ProcChance * (static_cast<float>(RangedProcs[i].chance) / 100.0f);
				if (zone->random.Roll(chance)) {
					LogCombat("Ranged proc [{}] procing spell [{}] ([{}] percent chance)", i, RangedProcs[i].spellID, chance);
					ExecWeaponProc(nullptr, RangedProcs[i].spellID, on);
					CheckNumHitsRemaining(NumHit::OffensiveSpellProcs, 0,
						RangedProcs[i].base_spellID);
				}
				else {
					LogCombat("Ranged proc [{}] failed to proc [{}] ([{}] percent chance)", i, RangedProcs[i].spellID, chance);
				}
			}
		}
	}

	if (poison_slot > -1) {
		bool one_shot = !RuleB(Combat, UseExtendedPoisonProcs);
		float chance = (one_shot) ? 100.0f : ProcChance * (static_cast<float>(SpellProcs[poison_slot].chance) / 100.0f);
		uint16 spell_id = SpellProcs[poison_slot].spellID;

		if (zone->random.Roll(chance)) {
			LogCombat("Poison proc [{}] procing spell [{}] ([{}] percent chance)", poison_slot, spell_id, chance);
			SendBeginCast(spell_id, 0);
			ExecWeaponProc(nullptr, spell_id, on, SpellProcs[poison_slot].level_override);
			if (one_shot) {
				RemoveProcFromWeapon(spell_id);
			}
		}
	}	

	if (HasSkillProcs() && hand != EQ::invslot::slotRange) { //We check ranged skill procs within the attack functions.
		uint16 skillinuse = 28;
		if (weapon)
			skillinuse = GetSkillByItemType(weapon->ItemType);

		TrySkillProc(on, skillinuse, 0, false, hand);
	}

	return;
}

void Mob::TryPetCriticalHit(Mob *defender, DamageHitInfo &hit)
{
	if (hit.damage_done < 1)
		return;

	// Allows pets to perform critical hits.
	// Each rank adds an additional 1% chance for any melee hit (primary, secondary, kick, bash, etc) to critical,
	// dealing up to 63% more damage. http://www.magecompendium.com/aa-short-library.html
	// appears to be 70% damage, unsure if changed or just bad info before

	Mob *owner = nullptr;
	int critChance = 0;
	critChance += RuleI(Combat, PetBaseCritChance); // 0 by default
	int critMod = 170;

	if (IsPet())
		owner = GetOwner();
	else if ((IsNPC() && CastToNPC()->GetSwarmOwner()))
		owner = entity_list.GetMobID(CastToNPC()->GetSwarmOwner());
	else
		return;

	if (!owner)
		return;

	int CritPetChance =
		owner->aabonuses.PetCriticalHit + owner->itembonuses.PetCriticalHit + owner->spellbonuses.PetCriticalHit;

	if (CritPetChance || critChance)
		// For pets use PetCriticalHit for base chance, pets do not innately critical with without it
		critChance += CritPetChance;

	if (critChance > 0) {
		if (zone->random.Roll(critChance)) {
			critMod += GetCritDmgMod(hit.skill);
			hit.damage_done += 5;
			hit.damage_done = (hit.damage_done * critMod) / 100;

			entity_list.FilteredMessageCloseString(
				this, /* Sender */
				false,  /* Skip Sender */
				RuleI(Range, CriticalDamage),
				Chat::MeleeCrit, /* Type: 301 */
				FilterMeleeCrits, /* FilterType: 12 */
				CRITICAL_HIT, /* MessageFormat: %1 scores a critical hit! (%2) */
				GetCleanName(), /* Message1 */
				itoa(hit.damage_done + hit.min_damage) /* Message2 */
			);

		}
	}
}

void Mob::TryCriticalHit(Mob *defender, DamageHitInfo &hit, ExtraAttackOptions *opts)
{
#ifdef LUA_EQEMU
	bool ignoreDefault = false;
	LuaParser::Instance()->TryCriticalHit(this, defender, hit, opts, ignoreDefault);

	if (ignoreDefault) {
		return;
	}
#endif

	if (hit.damage_done < 1 || !defender)
		return;

	// decided to branch this into it's own function since it's going to be duplicating a lot of the
	// code in here, but could lead to some confusion otherwise
	if ((IsPet() && GetOwner()->IsClient()) || (IsNPC() && CastToNPC()->GetSwarmOwner())) {
		TryPetCriticalHit(defender, hit);
		return;
	}

#ifdef BOTS
	if (this->IsPet() && this->GetOwner() && this->GetOwner()->IsBot()) {
		this->TryPetCriticalHit(defender, hit);
		return;
	}
#endif // BOTS

	if (IsNPC() && !RuleB(Combat, NPCCanCrit))
		return;

	// 1: Try Slay Undead
	if (defender->GetBodyType() == BT_Undead || defender->GetBodyType() == BT_SummonedUndead ||
		defender->GetBodyType() == BT_Vampire) {
		int SlayRateBonus = aabonuses.SlayUndead[0] + itembonuses.SlayUndead[0] + spellbonuses.SlayUndead[0];
		if (SlayRateBonus) {
			float slayChance = static_cast<float>(SlayRateBonus) / 10000.0f;
			if (zone->random.Roll(slayChance)) {
				int SlayDmgBonus = std::max(
					{ aabonuses.SlayUndead[1], itembonuses.SlayUndead[1], spellbonuses.SlayUndead[1] });
				hit.damage_done = std::max(hit.damage_done, hit.base_damage) + 5;
				hit.damage_done = (hit.damage_done * SlayDmgBonus) / 100;

				/* Female */
				if (GetGender() == 1) {
					entity_list.FilteredMessageCloseString(
						this, /* Sender */
						false, /* Skip Sender */
						RuleI(Range, CriticalDamage),
						Chat::MeleeCrit, /* Type: 301 */
						FilterMeleeCrits, /* FilterType: 12 */
						FEMALE_SLAYUNDEAD, /* MessageFormat: %1's holy blade cleanses her target!(%2) */
						GetCleanName(), /* Message1 */
						itoa(hit.damage_done + hit.min_damage) /* Message2 */
					);
				}
				/* Males and Neuter */
				else {
					entity_list.FilteredMessageCloseString(
						this, /* Sender */
						false, /* Skip Sender */
						RuleI(Range, CriticalDamage),
						Chat::MeleeCrit, /* Type: 301 */
						FilterMeleeCrits, /* FilterType: 12 */
						MALE_SLAYUNDEAD, /* MessageFormat: %1's holy blade cleanses his target!(%2)  */
						GetCleanName(), /* Message1 */
						itoa(hit.damage_done + hit.min_damage) /* Message2 */
					);
				}
				return;
			}
		}
	}

	// 2: Try Melee Critical
	// a lot of good info: http://giline.versus.jp/shiden/damage_e.htm, http://giline.versus.jp/shiden/su.htm

	// We either require an innate crit chance or some SPA 169 to crit
	bool innate_crit = false;
	int crit_chance = GetCriticalChanceBonus(hit.skill);
	if ((GetClass() == WARRIOR || GetClass() == BERSERKER) && GetLevel() >= 12)
		innate_crit = true;
	else if (GetClass() == RANGER && GetLevel() >= 12 && hit.skill == EQ::skills::SkillArchery)
		innate_crit = true;
	else if (GetClass() == ROGUE && GetLevel() >= 12 && hit.skill == EQ::skills::SkillThrowing)
		innate_crit = true;

	// we have a chance to crit!
	if (innate_crit || crit_chance) {
		int difficulty = 0;
		if (hit.skill == EQ::skills::SkillArchery)
			difficulty = RuleI(Combat, ArcheryCritDifficulty);
		else if (hit.skill == EQ::skills::SkillThrowing)
			difficulty = RuleI(Combat, ThrowingCritDifficulty);
		else
			difficulty = RuleI(Combat, MeleeCritDifficulty);
		int roll = zone->random.Int(1, difficulty);

		int dex_bonus = GetDEX();
		if (dex_bonus > 255)
			dex_bonus = 255 + ((dex_bonus - 255) / 5);
		dex_bonus += 45; // chances did not match live without a small boost

						 // so if we have an innate crit we have a better chance, except for ber throwing
		if (!innate_crit || (GetClass() == BERSERKER && hit.skill == EQ::skills::SkillThrowing))
			dex_bonus = dex_bonus * 3 / 5;

		if (crit_chance)
			dex_bonus += dex_bonus * crit_chance / 100;

		// check if we crited
		if (roll < dex_bonus) {
			// step 1: check for finishing blow
			if (TryFinishingBlow(defender, hit.damage_done))
				return;

			// step 2: calculate damage
			hit.damage_done = std::max(hit.damage_done, hit.base_damage) + 5;
			int og_damage = hit.damage_done;
			int crit_mod = 170 + GetCritDmgMod(hit.skill);
			if (crit_mod < 100) {
				crit_mod = 100;
			}

			hit.damage_done = hit.damage_done * crit_mod / 100;
			LogCombat("Crit success roll [{}] dex chance [{}] og dmg [{}] crit_mod [{}] new dmg [{}]", roll, dex_bonus, og_damage, crit_mod, hit.damage_done);

			// step 3: check deadly strike
			if (GetClass() == ROGUE && hit.skill == EQ::skills::SkillThrowing) {
				if (BehindMob(defender, GetX(), GetY())) {
					int chance = GetLevel() * 12;
					if (zone->random.Int(1, 1000) < chance) {
						// step 3a: check assassinate
						int assdmg = TryAssassinate(defender, hit.skill); // I don't think this is right
						if (assdmg) {
							hit.damage_done = assdmg;
							return;
						}
						hit.damage_done = hit.damage_done * 200 / 100;

						entity_list.FilteredMessageCloseString(
							this, /* Sender */
							false, /* Skip Sender */
							RuleI(Range, CriticalDamage),
							Chat::MeleeCrit, /* Type: 301 */
							FilterMeleeCrits, /* FilterType: 12 */
							DEADLY_STRIKE, /* MessageFormat: %1 scores a Deadly Strike!(%2) */
							GetCleanName(), /* Message1 */
							itoa(hit.damage_done + hit.min_damage) /* Message2 */
						);
						return;
					}
				}
			}

			// step 4: check crips
			// this SPA was reused on live ...
			bool berserk = spellbonuses.BerserkSPA || itembonuses.BerserkSPA || aabonuses.BerserkSPA;
			if (!berserk) {
				if (zone->random.Roll(GetCrippBlowChance())) {
					berserk = true;
				} // TODO: Holyforge is suppose to have an innate extra undead chance? 1/5 which matches the SPA crip though ...
			}

			if (IsBerserk() || berserk) {
				hit.damage_done += og_damage * 119 / 100;
				LogCombat("Crip damage [{}]", hit.damage_done);

				entity_list.FilteredMessageCloseString(
					this, /* Sender */
					false, /* Skip Sender */
					RuleI(Range, CriticalDamage),
					Chat::MeleeCrit, /* Type: 301 */
					FilterMeleeCrits, /* FilterType: 12 */
					CRIPPLING_BLOW, /* MessageFormat: %1 lands a Crippling Blow!(%2) */
					GetCleanName(), /* Message1 */
					itoa(hit.damage_done + hit.min_damage) /* Message2 */
				);

				// Crippling blows also have a chance to stun
				// Kayen: Crippling Blow would cause a chance to interrupt for npcs < 55, with a
				// staggers message.
				if (defender->GetLevel() <= 55 && !defender->GetSpecialAbility(UNSTUNABLE)) {
					defender->Emote("staggers.");
					defender->Stun(2000);
				}
				return;
			}

			/* Normal Critical hit message */
			entity_list.FilteredMessageCloseString(
				this, /* Sender */
				false, /* Skip Sender */
				RuleI(Range, CriticalDamage),
				Chat::MeleeCrit, /* Type: 301 */
				FilterMeleeCrits, /* FilterType: 12 */
				CRITICAL_HIT, /* MessageFormat: %1 scores a critical hit! (%2) */
				GetCleanName(), /* Message1 */
				itoa(hit.damage_done + hit.min_damage) /* Message2 */
			);
		}
	}
}

bool Mob::TryFinishingBlow(Mob *defender, int &damage)
{
	// base2 of FinishingBlowLvl is the HP limit (cur / max) * 1000, 10% is listed as 100
	if (defender && !defender->IsClient() && defender->GetHPRatio() < 10) {

		uint32 FB_Dmg =
			aabonuses.FinishingBlow[1] + spellbonuses.FinishingBlow[1] + itembonuses.FinishingBlow[1];

		uint32 FB_Level = 0;
		FB_Level = aabonuses.FinishingBlowLvl[0];
		if (FB_Level < spellbonuses.FinishingBlowLvl[0])
			FB_Level = spellbonuses.FinishingBlowLvl[0];
		else if (FB_Level < itembonuses.FinishingBlowLvl[0])
			FB_Level = itembonuses.FinishingBlowLvl[0];

		// modern AA description says rank 1 (500) is 50% chance
		int ProcChance =
			aabonuses.FinishingBlow[0] + spellbonuses.FinishingBlow[0] + spellbonuses.FinishingBlow[0];

		if (FB_Level && FB_Dmg && (defender->GetLevel() <= FB_Level) &&
			(ProcChance >= zone->random.Int(1, 1000))) {

			/* Finishing Blow Critical Message */
			entity_list.FilteredMessageCloseString(
				this, /* Sender */
				false, /* Skip Sender */
				RuleI(Range, CriticalDamage),
				Chat::MeleeCrit, /* Type: 301 */
				FilterMeleeCrits, /* FilterType: 12 */
				FINISHING_BLOW, /* MessageFormat: %1 scores a Finishing Blow!!) */
				GetCleanName() /* Message1 */
			);

			damage = FB_Dmg;
			return true;
		}
	}
	return false;
}

void Mob::DoRiposte(Mob *defender)
{
	LogCombat("Preforming a riposte");

	if (!defender)
		return;

	// so ahhh the angle you can riposte is larger than the angle you can hit :P
	if (!defender->IsFacingMob(this)) {
		defender->MessageString(Chat::TooFarAway, CANT_SEE_TARGET);
		return;
	}

	defender->Attack2(this, EQ::invslot::slotPrimary);
	if (HasDied())
		return;

	// this effect isn't used on live? See no AAs or spells
	int32 DoubleRipChance = defender->aabonuses.DoubleRiposte + defender->spellbonuses.DoubleRiposte +
		defender->itembonuses.DoubleRiposte;

	if (DoubleRipChance && zone->random.Roll(DoubleRipChance)) {
		Log(Logs::Detail, Logs::Combat,
			"Preforming a double riposted from SE_DoubleRiposte (%d percent chance)", DoubleRipChance);
		defender->Attack2(this, EQ::invslot::slotPrimary);
		if (HasDied())
			return;
	}

	DoubleRipChance = defender->aabonuses.GiveDoubleRiposte[0] + defender->spellbonuses.GiveDoubleRiposte[0] +
		defender->itembonuses.GiveDoubleRiposte[0];

	// Live AA - Double Riposte
	if (DoubleRipChance && zone->random.Roll(DoubleRipChance)) {
		Log(Logs::Detail, Logs::Combat,
			"Preforming a double riposted from SE_GiveDoubleRiposte base1 == 0 (%d percent chance)",
			DoubleRipChance);
		defender->Attack2(this, EQ::invslot::slotPrimary);
		if (HasDied())
			return;
	}

	// Double Riposte effect, allows for a chance to do RIPOSTE with a skill specific special attack (ie Return Kick).
	// Coded narrowly: Limit to one per client. Limit AA only. [1 = Skill Attack Chance, 2 = Skill]

	DoubleRipChance = defender->aabonuses.GiveDoubleRiposte[1];

	if (DoubleRipChance && zone->random.Roll(DoubleRipChance)) {
		LogCombat("Preforming a return SPECIAL ATTACK ([{}] percent chance)", DoubleRipChance);

		if (defender->GetClass() == MONK)
			defender->MonkSpecialAttack(this, defender->aabonuses.GiveDoubleRiposte[2]);
		else if (defender->IsClient()) // so yeah, even if you don't have the skill you can still do the attack :P (and we don't crash anymore)
			defender->CastToClient()->DoClassAttacks(this, defender->aabonuses.GiveDoubleRiposte[2], true);
	}
}

void Mob::ApplyMeleeDamageMods(uint16 skill, int &damage, Mob *defender, ExtraAttackOptions *opts)
{
	int dmgbonusmod = 0;

	dmgbonusmod += GetMeleeDamageMod_SE(skill);
	if (opts)
		dmgbonusmod += opts->melee_damage_bonus_flat;

	if (defender) {
		if (defender->IsClient() && defender->GetClass() == WARRIOR)
			dmgbonusmod -= 5;
		// 168 defensive
		dmgbonusmod += (defender->spellbonuses.MeleeMitigationEffect +
		                defender->itembonuses.MeleeMitigationEffect +
		                defender->aabonuses.MeleeMitigationEffect);
	}

	damage += damage * dmgbonusmod / 100;
}

bool Mob::HasDied() {
	bool Result = false;
	int32 hp_below = 0;

	hp_below = (GetDelayDeath() * -1);

	if ((GetHP()) <= (hp_below))
		Result = true;

	return Result;
}

const DamageTable &Mob::GetDamageTable() const
{
	static const DamageTable dmg_table[] = {
		{ 210, 49, 105 }, // 1-50
	{ 210, 49, 105 },
	{ 210, 49, 105 },
	{ 210, 49, 105 },
	{ 210, 49, 105 },
	{ 210, 49, 105 },
	{ 210, 49, 105 },
	{ 210, 49, 105 },
	{ 210, 49, 105 },
	{ 210, 49, 105 },
	{ 210, 49, 105 },
	{ 285, 23,  65 }, // 61
	{ 285, 23,  65 }, // 62
	{ 290, 21,  60 }, // 63
	{ 290, 21,  60 }, // 64
	{ 295, 19,  55 }, // 65
	{ 295, 19,  55 }, // 66
	{ 300, 19,  55 }, // 67
	{ 300, 19,  55 }, // 68
	{ 300, 19,  55 }, // 69
	{ 305, 19,  55 }, // 70
	{ 305, 19,  55 }, // 71
	{ 310, 17,  50 }, // 72
	{ 310, 17,  50 }, // 73
	{ 310, 17,  50 }, // 74
	{ 315, 17,  50 }, // 75
	{ 315, 17,  50 }, // 76
	{ 325, 17,  45 }, // 77
	{ 325, 17,  45 }, // 78
	{ 325, 17,  45 }, // 79
	{ 335, 17,  45 }, // 80
	{ 335, 17,  45 }, // 81
	{ 345, 17,  45 }, // 82
	{ 345, 17,  45 }, // 83
	{ 345, 17,  45 }, // 84
	{ 355, 17,  45 }, // 85
	{ 355, 17,  45 }, // 86
	{ 365, 17,  45 }, // 87
	{ 365, 17,  45 }, // 88
	{ 365, 17,  45 }, // 89
	{ 375, 17,  45 }, // 90
	{ 375, 17,  45 }, // 91
	{ 380, 17,  45 }, // 92
	{ 380, 17,  45 }, // 93
	{ 380, 17,  45 }, // 94
	{ 385, 17,  45 }, // 95
	{ 385, 17,  45 }, // 96
	{ 390, 17,  45 }, // 97
	{ 390, 17,  45 }, // 98
	{ 390, 17,  45 }, // 99
	{ 395, 17,  45 }, // 100
	{ 395, 17,  45 }, // 101
	{ 400, 17,  45 }, // 102
	{ 400, 17,  45 }, // 103
	{ 400, 17,  45 }, // 104
	{ 405, 17,  45 }  // 105
	};

	static const DamageTable mnk_table[] = {
		{ 220, 45, 100 }, // 1-50
	{ 220, 45, 100 },
	{ 220, 45, 100 },
	{ 220, 45, 100 },
	{ 220, 45, 100 },
	{ 220, 45, 100 },
	{ 220, 45, 100 },
	{ 220, 45, 100 },
	{ 220, 45, 100 },
	{ 220, 45, 100 },
	{ 220, 45, 100 },
	{ 290, 21,  60 }, // 61
	{ 290, 21,  60 }, // 62
	{ 295, 19,  55 }, // 63
	{ 295, 19,  55 }, // 64
	{ 300, 17,  50 }, // 65
	{ 300, 17,  50 }, // 66
	{ 310, 17,  50 }, // 67
	{ 310, 17,  50 }, // 68
	{ 310, 17,  50 }, // 69
	{ 320, 17,  50 }, // 70
	{ 320, 17,  50 }, // 71
	{ 325, 15,  45 }, // 72
	{ 325, 15,  45 }, // 73
	{ 325, 15,  45 }, // 74
	{ 330, 15,  45 }, // 75
	{ 330, 15,  45 }, // 76
	{ 335, 15,  40 }, // 77
	{ 335, 15,  40 }, // 78
	{ 335, 15,  40 }, // 79
	{ 345, 15,  40 }, // 80
	{ 345, 15,  40 }, // 81
	{ 355, 15,  40 }, // 82
	{ 355, 15,  40 }, // 83
	{ 355, 15,  40 }, // 84
	{ 365, 15,  40 }, // 85
	{ 365, 15,  40 }, // 86
	{ 375, 15,  40 }, // 87
	{ 375, 15,  40 }, // 88
	{ 375, 15,  40 }, // 89
	{ 385, 15,  40 }, // 90
	{ 385, 15,  40 }, // 91
	{ 390, 15,  40 }, // 92
	{ 390, 15,  40 }, // 93
	{ 390, 15,  40 }, // 94
	{ 395, 15,  40 }, // 95
	{ 395, 15,  40 }, // 96
	{ 400, 15,  40 }, // 97
	{ 400, 15,  40 }, // 98
	{ 400, 15,  40 }, // 99
	{ 405, 15,  40 }, // 100
	{ 405, 15,  40 }, // 101
	{ 410, 15,  40 }, // 102
	{ 410, 15,  40 }, // 103
	{ 410, 15,  40 }, // 104
	{ 415, 15,  40 }, // 105
	};

	bool monk = GetClass() == MONK;
	bool melee = IsWarriorClass();
	// tables caped at 105 for now -- future proofed for a while at least :P
	int level = std::min(static_cast<int>(GetLevel()), 105);

	if (!melee || (!monk && level < 51))
		return dmg_table[0];

	if (monk && level < 51)
		return mnk_table[0];

	auto &which = monk ? mnk_table : dmg_table;
	return which[level - 50];
}

void Mob::ApplyDamageTable(DamageHitInfo &hit)
{
#ifdef LUA_EQEMU
	bool ignoreDefault = false;
	LuaParser::Instance()->ApplyDamageTable(this, hit, ignoreDefault);

	if (ignoreDefault) {
		return;
	}
#endif

	// someone may want to add this to custom servers, can remove this if that's the case
	if (!IsClient()
#ifdef BOTS
		&& !IsBot()
#endif
		)
		return;
	// this was parsed, but we do see the min of 10 and the normal minus factor is 105, so makes sense
	if (hit.offense < 115)
		return;

	// things that come out to 1 dmg seem to skip this (ex non-bash slam classes)
	if (hit.damage_done < 2)
		return;

	auto &damage_table = GetDamageTable();

	if (zone->random.Roll(damage_table.chance) && !(hit.sitting))
		return;

	int basebonus = hit.offense - damage_table.minusfactor;
	basebonus = std::max(10, basebonus / 2);
	int extrapercent = zone->random.Roll0(basebonus);
	int percent = std::min(100 + extrapercent, damage_table.max_extra);
	Log(Logs::Detail, Logs::Attack, "damage done: %d, base bonus: %d, extrapercent: %d, percent: %d, sitting %d", hit.damage_done, basebonus, extrapercent, percent, hit.sitting);
	if (hit.sitting)
		percent = 100 + basebonus;
	hit.damage_done = (hit.damage_done * percent) / 100;

	if (IsWarriorClass() && GetLevel() > 54)
		hit.damage_done++;
	Log(Logs::Detail, Logs::Attack, "Damage table applied %d (max %d)", percent, damage_table.max_extra);
	Log(Logs::Detail, Logs::Attack, "hit.damage_done at end of ADT: %d", hit.damage_done);
}

void Mob::TrySkillProc(Mob *on, uint16 skill, uint16 ReuseTime, bool Success, uint16 hand, bool IsDefensive)
{

	if (!on) {
		SetTarget(nullptr);
		LogError("A null Mob object was passed to Mob::TrySkillProc for evaluation!");
		return;
	}

	if (!spellbonuses.LimitToSkill[skill] && !itembonuses.LimitToSkill[skill] && !aabonuses.LimitToSkill[skill])
		return;

	/*Allow one proc from each (Spell/Item/AA)
	Kayen: Due to limited avialability of effects on live it is too difficult
	to confirm how they stack at this time, will adjust formula when more data is avialablle to test.*/
	bool CanProc = true;

	uint16 base_spell_id = 0;
	uint16 proc_spell_id = 0;
	float ProcMod = 0;
	float chance = 0;

	if (IsDefensive)
		chance = on->GetSkillProcChances(ReuseTime, hand);
	else
		chance = GetSkillProcChances(ReuseTime, hand);

	if (spellbonuses.LimitToSkill[skill]) {

		for (int e = 0; e < MAX_SKILL_PROCS; e++) {
			if (CanProc &&
				((!Success && spellbonuses.SkillProc[e] && IsValidSpell(spellbonuses.SkillProc[e]))
					|| (Success && spellbonuses.SkillProcSuccess[e] && IsValidSpell(spellbonuses.SkillProcSuccess[e])))) {

				if (Success)
					base_spell_id = spellbonuses.SkillProcSuccess[e];
				else
					base_spell_id = spellbonuses.SkillProc[e];

				proc_spell_id = 0;
				ProcMod = 0;

				for (int i = 0; i < EFFECT_COUNT; i++) {

					if (spells[base_spell_id].effectid[i] == SE_SkillProc || spells[base_spell_id].effectid[i] == SE_SkillProcSuccess) {
						proc_spell_id = spells[base_spell_id].base[i];
						ProcMod = static_cast<float>(spells[base_spell_id].base2[i]);
					}

					else if (spells[base_spell_id].effectid[i] == SE_LimitToSkill && spells[base_spell_id].base[i] <= EQ::skills::HIGHEST_SKILL) {

						if (CanProc && spells[base_spell_id].base[i] == skill && IsValidSpell(proc_spell_id)) {
							float final_chance = chance * (ProcMod / 100.0f);
							if (zone->random.Roll(final_chance)) {
								ExecWeaponProc(nullptr, proc_spell_id, on);
								CheckNumHitsRemaining(NumHit::OffensiveSpellProcs, 0,
									base_spell_id);
								CanProc = false;
								break;
							}
						}
					}
					else {
						//Reset and check for proc in sequence
						proc_spell_id = 0;
						ProcMod = 0;
					}
				}
			}
		}
	}

	if (itembonuses.LimitToSkill[skill]) {
		CanProc = true;
		for (int e = 0; e < MAX_SKILL_PROCS; e++) {
			if (CanProc &&
				((!Success && itembonuses.SkillProc[e] && IsValidSpell(itembonuses.SkillProc[e]))
					|| (Success && itembonuses.SkillProcSuccess[e] && IsValidSpell(itembonuses.SkillProcSuccess[e])))) {

				if (Success)
					base_spell_id = itembonuses.SkillProcSuccess[e];
				else
					base_spell_id = itembonuses.SkillProc[e];

				proc_spell_id = 0;
				ProcMod = 0;

				for (int i = 0; i < EFFECT_COUNT; i++) {
					if (spells[base_spell_id].effectid[i] == SE_SkillProc || spells[base_spell_id].effectid[i] == SE_SkillProcSuccess) {
						proc_spell_id = spells[base_spell_id].base[i];
						ProcMod = static_cast<float>(spells[base_spell_id].base2[i]);
					}

					else if (spells[base_spell_id].effectid[i] == SE_LimitToSkill && spells[base_spell_id].base[i] <= EQ::skills::HIGHEST_SKILL) {

						if (CanProc && spells[base_spell_id].base[i] == skill && IsValidSpell(proc_spell_id)) {
							float final_chance = chance * (ProcMod / 100.0f);
							if (zone->random.Roll(final_chance)) {
								ExecWeaponProc(nullptr, proc_spell_id, on);
								CanProc = false;
								break;
							}
						}
					}
					else {
						proc_spell_id = 0;
						ProcMod = 0;
					}
				}
			}
		}
	}

	if (IsClient() && aabonuses.LimitToSkill[skill]) {

		CanProc = true;
		uint32 effect_id = 0;
		int32 base1 = 0;
		int32 base2 = 0;
		uint32 slot = 0;

		for (int e = 0; e < MAX_SKILL_PROCS; e++) {
			if (CanProc &&
				((!Success && aabonuses.SkillProc[e])
					|| (Success && aabonuses.SkillProcSuccess[e]))) {
				int aaid = 0;

				if (Success)
					base_spell_id = aabonuses.SkillProcSuccess[e];
				else
					base_spell_id = aabonuses.SkillProc[e];

				proc_spell_id = 0;
				ProcMod = 0;

				for (auto &rank_info : aa_ranks) {
					auto ability_rank = zone->GetAlternateAdvancementAbilityAndRank(rank_info.first, rank_info.second.first);
					auto ability = ability_rank.first;
					auto rank = ability_rank.second;

					if (!ability) {
						continue;
					}

					for (auto &effect : rank->effects) {
						effect_id = effect.effect_id;
						base1 = effect.base1;
						base2 = effect.base2;
						slot = effect.slot;

						if (effect_id == SE_SkillProc || effect_id == SE_SkillProcSuccess) {
							proc_spell_id = base1;
							ProcMod = static_cast<float>(base2);
						}
						else if (effect_id == SE_LimitToSkill && base1 <= EQ::skills::HIGHEST_SKILL) {

							if (CanProc && base1 == skill && IsValidSpell(proc_spell_id)) {
								float final_chance = chance * (ProcMod / 100.0f);

								if (zone->random.Roll(final_chance)) {
									ExecWeaponProc(nullptr, proc_spell_id, on);
									CanProc = false;
									break;
								}
							}
						}
						else {
							proc_spell_id = 0;
							ProcMod = 0;
						}
					}
				}
			}
		}
	}
}

float Mob::GetSkillProcChances(uint16 ReuseTime, uint16 hand) {

	uint32 weapon_speed;
	float ProcChance = 0;

	if (!ReuseTime && hand) {
		weapon_speed = GetWeaponSpeedbyHand(hand);
		ProcChance = static_cast<float>(weapon_speed) * (RuleR(Combat, AvgProcsPerMinute) / 60000.0f);
		if (hand != EQ::invslot::slotPrimary)
			ProcChance /= 2;
	}

	else
		ProcChance = static_cast<float>(ReuseTime) * (RuleR(Combat, AvgProcsPerMinute) / 60000.0f);

	return ProcChance;
}

bool Mob::TryRootFadeByDamage(int buffslot, Mob* attacker) {

	/*Dev Quote 2010: http://forums.station.sony.com/eq/posts/list.m?topic_id=161443
	The Viscid Roots AA does the following: Reduces the chance for root to break by X percent.
	There is no distinction of any kind between the caster inflicted damage, or anyone
	else's damage. There is also no distinction between Direct and DOT damage in the root code.

	General Mechanics
	- Check buffslot to make sure damage from a root does not cancel the root
	- If multiple roots on target, always and only checks first root slot and if broken only removes that slots root.
	- Only roots on determental spells can be broken by damage.
	- Root break chance values obtained from live parses.
	*/

	if (!attacker || !spellbonuses.Root[0] || spellbonuses.Root[1] < 0)
		return false;

	if (attacker->CastingSpellID() == 940) // Manastone
		return false;
		
	int BreakChance = 0;

	if (IsDetrimentalSpell(spellbonuses.Root[1]) && spellbonuses.Root[1] != buffslot) {
		BreakChance = RuleI(Spells, RootBreakFromSpells);
		if (attacker && attacker->IsClient() && IsClient()) {
			if (RuleI(World, PVPSettings) > 0) //All PVP servers is default 75% chance for root to break
				BreakChance = 75;

			if (RuleI(Spells, PVPRootBreakFromSpells) > 0)
				BreakChance = RuleI(Spells, PVPRootBreakFromSpells);
		}


		BreakChance -= BreakChance * buffs[spellbonuses.Root[1]].RootBreakChance / 100;
		int level_diff = attacker->GetLevel() - GetLevel();

		//Use baseline if level difference <= 1 (ie. If target is (1) level less than you, or equal or greater level)

		if (level_diff == 2)
			BreakChance = (BreakChance * 80) / 100; //Decrease by 20%;

		else if (level_diff >= 3 && level_diff <= 20)
			BreakChance = (BreakChance * 60) / 100; //Decrease by 40%;

		else if (level_diff > 21)
			BreakChance = (BreakChance * 20) / 100; //Decrease by 80%;

		if (BreakChance < 1)
			BreakChance = 1;

		if (zone->random.Roll(BreakChance)) {

			if (!TryFadeEffect(spellbonuses.Root[1])) {
				BuffFadeBySlot(spellbonuses.Root[1]);
				LogCombat("Spell broke root! BreakChance percent chance");
				return true;
			}
		}
	}


	LogCombat("Spell did not break root. BreakChance percent chance");
	return false;
}

bool Mob::TrySnareFadeByDamage(Mob* attacker) {

	/*Dev Quote 2010: http://forums.station.sony.com/eq/posts/list.m?topic_id=161443
	The Viscid Roots AA does the following: Reduces the chance for root to break by X percent.
	There is no distinction of any kind between the caster inflicted damage, or anyone
	else's damage. There is also no distinction between Direct and DOT damage in the root code.

	General Mechanics
	- Check buffslot to make sure damage from a root does not cancel the root
	- If multiple roots on target, always and only checks first root slot and if broken only removes that slots root.
	- Only roots on determental spells can be broken by damage.
	- Root break chance values obtained from live parses.
	*/

	if (!attacker)
		return false;
	
	int SnareSlot = GetFirstSnareSlot();
	
	if (SnareSlot < 0)
		return false;

	if (attacker->CastingSpellID() == 940) // Manastone
		return false;
		
	int BreakChance = RuleI(Spells, PVPSnareBreakFromSpells);

	int level_diff = attacker->GetLevel() - GetLevel();

	//Use baseline if level difference <= 1 (ie. If target is (1) level less than you, or equal or greater level)

	if (level_diff == 2)
		BreakChance = (BreakChance * 80) / 100; //Decrease by 20%;
	else if (level_diff >= 3 && level_diff <= 20)
		BreakChance = (BreakChance * 60) / 100; //Decrease by 40%;
	else if (level_diff > 21)
		BreakChance = (BreakChance * 20) / 100; //Decrease by 80%;
	if (BreakChance < 1)
		BreakChance = 1;

	if (zone->random.Roll(BreakChance)) {
		if (!TryFadeEffect(SnareSlot)) {
			BuffFadeBySlot(SnareSlot);
			LogCombat("Spell broke root! %d percent chance");
			return true;
		}
	}

	LogCombat("Spell did not break root. BreakChance percent chance");
	return false;
}

int32 Mob::RuneAbsorb(int32 damage, uint16 type)
{
	uint32 buff_max = GetMaxTotalSlots();
	if (type == SE_Rune) {
		for (uint32 slot = 0; slot < buff_max; slot++) {
			if (slot == spellbonuses.MeleeRune[1] && spellbonuses.MeleeRune[0] && buffs[slot].melee_rune && IsValidSpell(buffs[slot].spellid)) {
				int melee_rune_left = buffs[slot].melee_rune;

				if (melee_rune_left > damage)
				{
					melee_rune_left -= damage;
					buffs[slot].melee_rune = melee_rune_left;
					return -6;
				}

				else
				{
					if (melee_rune_left > 0)
						damage -= melee_rune_left;

					if (!TryFadeEffect(slot))
						BuffFadeBySlot(slot);
				}
			}
		}
	}

	else {
		for (uint32 slot = 0; slot < buff_max; slot++) {
			if (slot == spellbonuses.AbsorbMagicAtt[1] && spellbonuses.AbsorbMagicAtt[0] && buffs[slot].magic_rune && IsValidSpell(buffs[slot].spellid)) {
				int magic_rune_left = buffs[slot].magic_rune;
				if (magic_rune_left > damage)
				{
					magic_rune_left -= damage;
					buffs[slot].magic_rune = magic_rune_left;
					return 0;
				}

				else
				{
					if (magic_rune_left > 0)
						damage -= magic_rune_left;

					if (!TryFadeEffect(slot))
						BuffFadeBySlot(slot);
				}
			}
		}
	}

	return damage;
}

void Mob::CommonOutgoingHitSuccess(Mob* defender, DamageHitInfo &hit, ExtraAttackOptions *opts)
{
	if (!defender)
		return;

#ifdef LUA_EQEMU
	bool ignoreDefault = false;
	LuaParser::Instance()->CommonOutgoingHitSuccess(this, defender, hit, opts, ignoreDefault);

	if (ignoreDefault) {
		return;
	}
#endif

	// BER weren't parsing the halving
	if (hit.skill == EQ::skills::SkillArchery ||
		(hit.skill == EQ::skills::SkillThrowing && GetClass() != BERSERKER))
		hit.damage_done /= 2;

	if (hit.damage_done < 1)
		hit.damage_done = 1;

	if (hit.skill == EQ::skills::SkillArchery) {
		int bonus = aabonuses.ArcheryDamageModifier + itembonuses.ArcheryDamageModifier + spellbonuses.ArcheryDamageModifier;
		hit.damage_done += hit.damage_done * bonus / 100;
		int headshot = TryHeadShot(defender, hit.skill);
		if (headshot > 0) {
			hit.damage_done = headshot;
		}
		else if (GetClass() == RANGER && GetLevel() > 50) { // no double dmg on headshot
			if (/*defender->IsNPC() &&*/ !defender->IsMoving() && !defender->IsRooted()) {
				hit.damage_done *= 2;
				//Message_StringID(Chat::MeleeCrit, BOW_DOUBLE_DAMAGE);
			}
		}
	}

	int extra_mincap = 0;
	int min_mod = hit.base_damage * GetMeleeMinDamageMod_SE(hit.skill) / 100;
	if (hit.skill == EQ::skills::SkillBackstab) {
		extra_mincap = GetLevel() < 7 ? 7 : GetLevel();
		if (GetLevel() >= 60)
			extra_mincap = GetLevel() * 2;
		else if (GetLevel() > 50)
			extra_mincap = GetLevel() * 3 / 2;
		if (IsSpecialAttack(eSpecialAttacks::ChaoticStab)) {
			hit.damage_done = extra_mincap;
		}
		else {
			int ass = TryAssassinate(defender, hit.skill);
			if (ass > 0)
				hit.damage_done = ass;
		}
	}
	else if (hit.skill == EQ::skills::SkillFrenzy && GetClass() == BERSERKER && GetLevel() > 50) {
		extra_mincap = 4 * GetLevel() / 5;
	}

	// this has some weird ordering
	// Seems the crit message is generated before some of them :P

	// worn item +skill dmg, SPA 220, 418. Live has a normalized version that should be here too
	hit.min_damage += GetSkillDmgAmt(hit.skill);

	// shielding mod2
	if (defender->itembonuses.MeleeMitigation)
		hit.min_damage -= hit.min_damage * defender->itembonuses.MeleeMitigation / 100;

	ApplyMeleeDamageMods(hit.skill, hit.damage_done, defender, opts);
	min_mod = std::max(min_mod, extra_mincap);
	if (min_mod && hit.damage_done < min_mod) // SPA 186
		hit.damage_done = min_mod;

	TryCriticalHit(defender, hit, opts);

	hit.damage_done += hit.min_damage;
	if (IsClient()) {
		int extra = 0;
		switch (hit.skill) {
		case EQ::skills::SkillThrowing:
		case EQ::skills::SkillArchery:
			extra = CastToClient()->GetHeroicDEX() / 10;
			break;
		default:
			extra = CastToClient()->GetHeroicSTR() / 10;
			break;
		}
		hit.damage_done += extra;
	}

	// this appears where they do special attack dmg mods
	int spec_mod = 0;
	if (IsSpecialAttack(eSpecialAttacks::Rampage)) {
		int mod = GetSpecialAbilityParam(SPECATK_RAMPAGE, 2);
		if (mod > 0)
			spec_mod = mod;
		if ((IsPet() || IsTempPet()) && IsPetOwnerClient()) {
			int spell = spellbonuses.PC_Pet_Rampage[1] + itembonuses.PC_Pet_Rampage[1] + aabonuses.PC_Pet_Rampage[1];
			if (spell > spec_mod)
				spec_mod = spell;
		}
	}
	else if (IsSpecialAttack(eSpecialAttacks::AERampage)) {
		int mod = GetSpecialAbilityParam(SPECATK_AREA_RAMPAGE, 2);
		if (mod > 0)
			spec_mod = mod;
	}
	if (spec_mod > 0)
		hit.damage_done = (hit.damage_done * spec_mod) / 100;

	hit.damage_done += (hit.damage_done * defender->GetSkillDmgTaken(hit.skill, opts) / 100) + (defender->GetFcDamageAmtIncoming(this, 0, true, hit.skill));

	CheckNumHitsRemaining(NumHit::OutgoingHitSuccess);
}

void Mob::CommonBreakInvisibleFromCombat()
{
	//break invis when you attack
	if (invisible) {
		LogCombat("Removing invisibility due to melee attack");
		BuffFadeByEffect(SE_Invisibility);
		BuffFadeByEffect(SE_Invisibility2);
		invisible = false;
	}
	if (invisible_undead) {
		LogCombat("Removing invisibility vs. undead due to melee attack");
		BuffFadeByEffect(SE_InvisVsUndead);
		BuffFadeByEffect(SE_InvisVsUndead2);
		invisible_undead = false;
	}
	if (invisible_animals) {
		LogCombat("Removing invisibility vs. animals due to melee attack");
		BuffFadeByEffect(SE_InvisVsAnimals);
		invisible_animals = false;
	}

	CancelSneakHide();
    SetInvisible(0);

	if (spellbonuses.NegateIfCombat)
		BuffFadeByEffect(SE_NegateIfCombat);

	hidden = false;
	improved_hidden = false;
}

/* Dev quotes:
* Old formula
*	 Final delay = (Original Delay / (haste mod *.01f)) + ((Hundred Hands / 100) * Original Delay)
* New formula
*	 Final delay = (Original Delay / (haste mod *.01f)) + ((Hundred Hands / 1000) * (Original Delay / (haste mod *.01f))
* Base Delay	  20			  25			  30			  37
* Haste		   2.25			2.25			2.25			2.25
* HHE (old)	  -17			 -17			 -17			 -17
* Final Delay	 5.488888889	 6.861111111	 8.233333333	 10.15444444
*
* Base Delay	  20			  25			  30			  37
* Haste		   2.25			2.25			2.25			2.25
* HHE (new)	  -383			-383			-383			-383
* Final Delay	 5.484444444	 6.855555556	 8.226666667	 10.14622222
*
* Difference	 -0.004444444   -0.005555556   -0.006666667   -0.008222222
*
* These times are in 10th of a second
*/

void Mob::SetAttackTimer()
{
	attack_timer.SetAtTrigger(4000, true);
}

void Client::SetAttackTimer()
{
	float haste_mod = GetHaste() * 0.01f;

	//default value for attack timer in case they have
	//an invalid weapon equipped:
	attack_timer.SetAtTrigger(4000, true);

	Timer *TimerToUse = nullptr;

	for (int i = EQ::invslot::slotRange; i <= EQ::invslot::slotSecondary; i++) {
		//pick a timer
		if (i == EQ::invslot::slotPrimary)
			TimerToUse = &attack_timer;
		else if (i == EQ::invslot::slotRange)
			TimerToUse = &ranged_timer;
		else if (i == EQ::invslot::slotSecondary)
			TimerToUse = &attack_dw_timer;
		else	//invalid slot (hands will always hit this)
			continue;

		const EQ::ItemData *ItemToUse = nullptr;

		//find our item
		EQ::ItemInstance *ci = GetInv().GetItem(i);
		if (ci)
			ItemToUse = ci->GetItem();

		//special offhand stuff
		if (i == EQ::invslot::slotSecondary) {
			//if we cant dual wield, skip it
			if (!CanThisClassDualWield() || HasTwoHanderEquipped()) {
				attack_dw_timer.Disable();
				continue;
			}
		}

		//see if we have a valid weapon
		if (ItemToUse != nullptr) {
			//check type and damage/delay
			if (!ItemToUse->IsClassCommon()
				|| ItemToUse->Damage == 0
				|| ItemToUse->Delay == 0) {
				//no weapon
				ItemToUse = nullptr;
			}
			// Check to see if skill is valid
			else if ((ItemToUse->ItemType > EQ::item::ItemTypeLargeThrowing) &&
				(ItemToUse->ItemType != EQ::item::ItemTypeMartial) &&
				(ItemToUse->ItemType != EQ::item::ItemType2HPiercing)) {
				//no weapon
				ItemToUse = nullptr;
			}
		}

		int hhe = itembonuses.HundredHands + spellbonuses.HundredHands;
		int speed = 0;
		int delay = 3500;

		//if we have no weapon..
		if (ItemToUse == nullptr)
			delay = 100 * GetHandToHandDelay();
		else
			//we have a weapon, use its delay
			delay = 100 * ItemToUse->Delay;

		speed = delay / haste_mod;

		if (ItemToUse && ItemToUse->ItemType == EQ::item::ItemTypeBow) {
			// Live actually had a bug here where they would return the non-modified attack speed
			// rather than the cap ...
			speed = std::max(speed - GetQuiverHaste(speed), RuleI(Combat, QuiverHasteCap));
		}
		else {
			if (RuleB(Spells, Jun182014HundredHandsRevamp))
				speed = static_cast<int>(speed + ((hhe / 1000.0f) * speed));
			else
				speed = static_cast<int>(speed + ((hhe / 100.0f) * delay));
		}
		TimerToUse->SetAtTrigger(std::max(RuleI(Combat, MinHastedDelay), speed), true, true);
	}
}

void NPC::SetAttackTimer()
{
	float haste_mod = GetHaste() * 0.01f;

	//default value for attack timer in case they have
	//an invalid weapon equipped:
	attack_timer.SetAtTrigger(4000, true);

	Timer *TimerToUse = nullptr;
	int hhe = itembonuses.HundredHands + spellbonuses.HundredHands;

	// Technically NPCs should do some logic for weapons, but the effect is minimal
	// What they do is take the lower of their set delay and the weapon's
	// ex. Mob's delay set to 20, weapon set to 19, delay 19
	// Mob's delay set to 20, weapon set to 21, delay 20
	int speed = 0;
	if (RuleB(Spells, Jun182014HundredHandsRevamp))
		speed = static_cast<int>((attack_delay / haste_mod) + ((hhe / 1000.0f) * (attack_delay / haste_mod)));
	else
		speed = static_cast<int>((attack_delay / haste_mod) + ((hhe / 100.0f) * attack_delay));

	for (int i = EQ::invslot::slotRange; i <= EQ::invslot::slotSecondary; i++) {
		//pick a timer
		if (i == EQ::invslot::slotPrimary)
			TimerToUse = &attack_timer;
		else if (i == EQ::invslot::slotRange)
			TimerToUse = &ranged_timer;
		else if (i == EQ::invslot::slotSecondary)
			TimerToUse = &attack_dw_timer;
		else	//invalid slot (hands will always hit this)
			continue;

		//special offhand stuff
		if (i == EQ::invslot::slotSecondary) {
			// SPECATK_QUAD is uncheesable
			if (!CanThisClassDualWield() || (HasTwoHanderEquipped() && !GetSpecialAbility(SPECATK_QUAD))) {
				attack_dw_timer.Disable();
				continue;
			}
		}

		TimerToUse->SetAtTrigger(std::max(RuleI(Combat, MinHastedDelay), speed), true, true);
	}
}

void Client::DoAttackRounds(Mob *target, int hand, bool IsFromSpell, bool targetSitting)
{
	if (!target)
		return;
	
	// Sit Damage
	if (target->IsClient())
	{
		target->CastToClient()->sitting_for_attack = false;
		if (target->CastToClient()->IsSitting())
			target->CastToClient()->sitting_for_attack = true;
	}

	// Attack(target, hand, false, false, IsFromSpell, nullptr, targetSitting);
	Attack2(target, hand);

	bool candouble = CanThisClassDoubleAttack();
	// extra off hand non-sense, can only double with skill of 150 or above
	// or you have any amount of GiveDoubleAttack
	if (candouble && hand == EQ::invslot::slotSecondary)
		candouble =
		GetSkill(EQ::skills::SkillDoubleAttack) > 149 ||
		(aabonuses.GiveDoubleAttack + spellbonuses.GiveDoubleAttack + itembonuses.GiveDoubleAttack) > 0;

	if (candouble) {
		CheckIncreaseSkill(EQ::skills::SkillDoubleAttack, target, -10);
		if (CheckDoubleAttack()) {
			//Attack(target, hand, false, false, IsFromSpell, nullptr, targetSitting);
			Attack2(target, hand);

			// Modern AA description: Increases your chance of ... performing one additional hit with a 2-handed weapon when double attacking by 2%.
			if (hand == EQ::invslot::slotPrimary) {
				auto extraattackchance = aabonuses.ExtraAttackChance + spellbonuses.ExtraAttackChance +
					itembonuses.ExtraAttackChance;
				if (extraattackchance && HasTwoHanderEquipped() && zone->random.Roll(extraattackchance))
					Attack2(target, hand);
			}

			// you can only triple from the main hand
			if (hand == EQ::invslot::slotPrimary && CanThisClassTripleAttack()) {
				CheckIncreaseSkill(EQ::skills::SkillTripleAttack, target, -10);
				if (CheckTripleAttack()) {
					//Attack(target, hand, false, false, IsFromSpell, nullptr, targetSitting);
					Attack2(target, hand);
					auto flurrychance = aabonuses.FlurryChance + spellbonuses.FlurryChance +
						itembonuses.FlurryChance;
						
					if (flurrychance && zone->random.Roll(flurrychance)) {
						Attack2(target, hand);
						if (zone->random.Roll(flurrychance))
							Attack2(target, hand);
						MessageString(Chat::NPCFlurry, YOU_FLURRY);

					}
				}
			}
		}
	}
}

bool Mob::CheckDualWield()
{
	// Pets /might/ follow a slightly different progression
	// although it could all be from pets having different skills than most mobs
	int chance = GetSkill(EQ::skills::SkillDualWield);
	if (GetLevel() > 35)
		chance += GetLevel();

	chance += aabonuses.Ambidexterity + spellbonuses.Ambidexterity + itembonuses.Ambidexterity;
	int per_inc = spellbonuses.DualWieldChance + aabonuses.DualWieldChance + itembonuses.DualWieldChance;
	if (per_inc)
		chance += chance * per_inc / 100;
	
	return zone->random.Int(1, 375) <= chance;
}

bool Client::CheckDualWield()
{
	int chance = GetSkill(EQ::skills::SkillDualWield) + GetLevel();

	chance += aabonuses.Ambidexterity + spellbonuses.Ambidexterity + itembonuses.Ambidexterity;
	int per_inc = spellbonuses.DualWieldChance + aabonuses.DualWieldChance + itembonuses.DualWieldChance;
	if (per_inc)
		chance += chance * per_inc / 100;

	return zone->random.Int(1, 375) <= chance;
}

void Mob::DoMainHandAttackRounds(Mob *target, ExtraAttackOptions *opts)
{
	if (!target)
		return;

	if (RuleB(Combat, UseLiveCombatRounds)) {
		// A "quad" on live really is just a successful dual wield where both double attack
		// The mobs that could triple lost the ability to when the triple attack skill was added in
		Attack2(target, EQ::invslot::slotPrimary);
		if (CanThisClassDoubleAttack() && CheckDoubleAttack()) {
			Attack2(target, EQ::invslot::slotPrimary);
			if ((IsPet() || IsTempPet()) && IsPetOwnerClient()) {
				int chance = spellbonuses.PC_Pet_Flurry + itembonuses.PC_Pet_Flurry + aabonuses.PC_Pet_Flurry;
				if (chance && zone->random.Roll(chance))
					Flurry(nullptr);
			}
		}
		return;
	}

	if (IsNPC()) {
		int16 n_atk = CastToNPC()->GetNumberOfAttacks();
		if (n_atk <= 1) {
			Attack2(target, EQ::invslot::slotPrimary);
		}
		else {
			for (int i = 0; i < n_atk; ++i) {
				Attack2(target, EQ::invslot::slotPrimary);
			}
		}
	}
	else {
		Attack2(target, EQ::invslot::slotPrimary);
	}

	// we use this random value in three comparisons with different
	// thresholds, and if its truely random, then this should work
	// out reasonably and will save us compute resources.
	int32 RandRoll = zone->random.Int(0, 99);
	if ((CanThisClassDoubleAttack() || GetSpecialAbility(SPECATK_TRIPLE) || GetSpecialAbility(SPECATK_QUAD))
		// check double attack, this is NOT the same rules that clients use...
		&&
		RandRoll < (GetLevel() + NPCDualAttackModifier)) {
		Attack2(target, EQ::invslot::slotPrimary);
		// lets see if we can do a triple attack with the main hand
		// pets are excluded from triple and quads...
		if ((GetSpecialAbility(SPECATK_TRIPLE) || GetSpecialAbility(SPECATK_QUAD)) && !IsPet() &&
			RandRoll < (GetLevel() + NPCTripleAttackModifier)) {
			Attack2(target, EQ::invslot::slotPrimary);
			// now lets check the quad attack
			if (GetSpecialAbility(SPECATK_QUAD) && RandRoll < (GetLevel() + NPCQuadAttackModifier)) {
				Attack2(target, EQ::invslot::slotPrimary);
			}
		}
	}
}

void Mob::DoOffHandAttackRounds(Mob *target, ExtraAttackOptions *opts)
{
	if (!target)
		return;
	// Mobs will only dual wield w/ the flag or have a secondary weapon
	// For now, SPECATK_QUAD means innate DW when Combat:UseLiveCombatRounds is true
	if ((GetSpecialAbility(SPECATK_INNATE_DW) ||
		(RuleB(Combat, UseLiveCombatRounds) && GetSpecialAbility(SPECATK_QUAD))) ||
		GetEquippedItemFromTextureSlot(EQ::textures::weaponSecondary) != 0) {
		if (CheckDualWield()) {
			Attack2(target, EQ::invslot::slotSecondary);
			if (CanThisClassDoubleAttack() && GetLevel() > 35 && CheckDoubleAttack()) {
				Attack2(target, EQ::invslot::slotSecondary);

				if ((IsPet() || IsTempPet()) && IsPetOwnerClient()) {
					int chance = spellbonuses.PC_Pet_Flurry + itembonuses.PC_Pet_Flurry + aabonuses.PC_Pet_Flurry;
					if (chance && zone->random.Roll(chance))
						Flurry(nullptr);
				}
			}
		}
	}
}

bool Mob::GetWasSpawnedInWater() const {
	return spawned_in_water;
}

void Mob::SetSpawnedInWater(bool spawned_in_water) {
	Mob::spawned_in_water = spawned_in_water;
}

int32 Mob::GetHPRegen() const
{
	return hp_regen;
}

int32 Mob::GetManaRegen() const
{
	return mana_regen;
}

//note: throughout this method, setting `damage` to a negative is a way to
//stop the attack calculations
bool Client::Attack2(Mob* other, int hand, int damagePct)
{
	if (!other) {
		SetTarget(nullptr);
		Log(Logs::General, Logs::Error, "A null Mob object was passed to Client::Attack() for evaluation!");
		return false;
	}

	if (hand != EQ::invslot::slotSecondary)
		hand = EQ::invslot::slotPrimary;

	Log(Logs::Detail, Logs::Combat, "Attacking %s with hand %d", other?other->GetName():"(nullptr)", hand);

	//SetAttackTimer();
	if (
		(IsCasting() && GetClass() != BARD && !m_rampaging)
		|| other == nullptr
		|| ((IsClient() && CastToClient()->dead) || (other->IsClient() && other->CastToClient()->dead))
		|| (GetHP() < 0)
		|| (!IsAttackAllowed(other))
		) {
		Log(Logs::Detail, Logs::Combat, "Attack canceled, invalid circumstances.");
		return false; // Only bards can attack while casting
	}

	if(DivineAura() && !GetGM()) {//cant attack while invulnerable unless your a gm
		Log(Logs::Detail, Logs::Combat, "Attack canceled, Divine Aura is in effect.");
		MessageString(Chat::DefaultText, DIVINE_AURA_NO_ATK);	//You can't attack while invulnerable!
		return false;
	}

	if (GetFeigned() || other->HasDied())
		return false;

	if (!GetTarget())
		SetTarget(other);

	// ItemInst* weapon = GetInv().GetItem(hand);
	EQ::ItemInstance* weapon = GetInv().GetItem(hand);

	if(weapon != nullptr) {
		if (!weapon->IsWeapon()) {
			Log(Logs::Detail, Logs::Combat, "Attack canceled, Item %s (%d) is not a weapon.", weapon->GetItem()->Name, weapon->GetID());
			return(false);
		}
		Log(Logs::Detail, Logs::Combat, "Attacking with weapon: %s (%d)", weapon->GetItem()->Name, weapon->GetID());
	} else {
		Log(Logs::Detail, Logs::Combat, "Attacking without a weapon.");
	}

	// calculate attack_skill and skillinuse depending on hand and weapon
	// also send Packet to near clients
	EQ::skills::SkillType skillinuse;
	// AttackAnimation(skillinuse, hand, weapon);  // change order of parameters
	skillinuse = AttackAnimation(hand, weapon, skillinuse);
	Log(Logs::Detail, Logs::Combat, "Attacking with %s in slot %d using skill %d", weapon?weapon->GetItem()->Name:"Fist", hand, skillinuse);

	// Now figure out damage
	int damage = 1;
	uint8 mylevel = GetLevel();
	int baseDamage = GetBaseDamage2(other, hand);

	// anti-twink damage caps.  Taken from decompiles
	if (mylevel < 10)
	{
		switch (GetClass())
		{
		case DRUID:
		case CLERIC:
		case SHAMAN:
			if (baseDamage > 9)
				baseDamage = 9;
			break;
		case WIZARD:
		case MAGICIAN:
		case NECROMANCER:
		case ENCHANTER:
			if (baseDamage > 6)
				baseDamage = 6;
			break;
		default:
			if (baseDamage > 10)
				baseDamage = 10;
		}
	}
	else if (mylevel < 20)
	{
		switch (GetClass())
		{
		case DRUID:
		case CLERIC:
		case SHAMAN:
			if (baseDamage > 12)
				baseDamage = 12;
			break;
		case WIZARD:
		case MAGICIAN:
		case NECROMANCER:
		case ENCHANTER:
			if (baseDamage > 10)
				baseDamage = 10;
			break;
		default:
			if (baseDamage > 14)
				baseDamage = 14;
		}
	}
	else if (mylevel < 30)
	{
		switch (GetClass())
		{
		case DRUID:
		case CLERIC:
		case SHAMAN:
			if (baseDamage > 20)
				baseDamage = 20;
			break;
		case WIZARD:
		case MAGICIAN:
		case NECROMANCER:
		case ENCHANTER:
			if (baseDamage > 12)
				baseDamage = 12;
			break;
		default:
			if (baseDamage > 30)
				baseDamage = 30;
		}
	}
	else if (mylevel < 40)
	{
		switch (GetClass())
		{
		case DRUID:
		case CLERIC:
		case SHAMAN:
			if (baseDamage > 26)
				baseDamage = 26;
			break;
		case WIZARD:
		case MAGICIAN:
		case NECROMANCER:
		case ENCHANTER:
			if (baseDamage > 18)
				baseDamage = 18;
			break;
		default:
			if (baseDamage > 60)
				baseDamage = 60;
		}
	}
	/*
	// these are in the decompile but so unrealistic, commenting them out for cycles
	// also caps GM weapons
	else
	{
		switch (GetClass())
		{
		case DRUID:
		case CLERIC:
		case SHAMAN:
			if (baseDamage > 80)
				baseDamage = 80;
			break;
		case WIZARD:
		case MAGICIAN:
		case NECROMANCER:
		case ENCHANTER:
			if (baseDamage > 40)
				baseDamage = 40;
			break;
		default:
			if (baseDamage > 200)
				baseDamage = 200;
		}
	}*/
	
	int damageBonus = 0;
	if (hand == EQ::invslot::slotPrimary)
		damageBonus = GetDamageBonus();
	int hate = baseDamage + damageBonus;

	if (other->IsImmuneToMelee(this, hand))
	{
		damage = DMG_INVULNERABLE;
	}

	else
	{
		// check avoidance skills
		other->AvoidDamage2(this, damage);

		//riposte
		if (damage == DMG_RIPOSTED)
		{
			DoRiposte(other);
			if (IsDead()) return false;
		}

		if (damage > 0)
		{
			// swing not avoided by skills; do avoidance AC check
			if (!other->AvoidanceCheck(this, skillinuse))
			{
				Log(Logs::Detail, Logs::Combat, "Attack missed. Damage set to 0.");
				damage = DMG_MISS;
			}
		}

		if (damage > 0)
		{
			//try a finishing blow.. if successful end the attack
			if(TryFinishingBlow2(other, skillinuse, damageBonus))
				return (true);
			
			damage = damageBonus + CalcMeleeDamage(other, baseDamage, skillinuse);
			
			if (damagePct <= 0)
				damagePct = 100;
			damage = damage * damagePct / 100;

			// Disabled until PoP I think
			//other->TryShielderDamage(this, damage, skillinuse);		// warrior /shield
			TryCriticalHit2(other, skillinuse, damage, baseDamage, damageBonus);

			CheckIncreaseSkill(skillinuse, other, -11);
			CheckIncreaseSkill(EQ::skills::SkillOffense, other, -10);
			if((IsClient() || (IsPet() && GetOwner()->IsClient())) && other->IsClient()) { //Dismount on PVP damage
				other->CastToClient()->ClearHorse();
			}
			Log(Logs::Detail, Logs::Combat, "Damage calculated to %d (str %d, skill %d, DMG %d, lv %d)",
				damage, GetSTR(), GetSkill(skillinuse), baseDamage, mylevel);

		}
	}
	


	// Hate Generation is on a per swing basis, regardless of a hit, miss, or block, its always the same.
	// If we are this far, this means we are atleast making a swing.
	other->AddToHateList(this, hate);
	
	// Melee Mitigation Effect no longer in CalcMeleeDamage()
	damage += damage * other->GetSpellBonuses().MeleeMitigationEffect / 100;

	///////////////////////////////////////////////////////////
	////// Send Attack Damage
	///////////////////////////////////////////////////////////
	other->Damage(this, damage, SPELL_UNKNOWN, skillinuse);

	if (IsDead()) return false;

	MeleeLifeTap(damage);

/*
	if (damage > 0)
	{
		if (has_poison_proc && hand == MainPrimary)
		{
			if (TryPosionProc(other))
			{
				has_poison_proc = false;
			}
		}
	}
*/
	CommonBreakInvisNoSneak();

	if (damage > 0)
		return true;

	else
		return false;
}

// returns the client's weapon (or hand to hand) damage
// slot parameter should be one of: MainPrimary, MainSecondary, MainRange, MainAmmo
// does not check for immunities
// calling this with MainRange will also add the arrow damage
int Client::GetBaseDamage2(Mob *defender, int slot)
{
	if (slot != EQ::invslot::slotSecondary && slot != EQ::invslot::slotRange && slot != EQ::invslot::slotAmmo)
		slot = EQ::invslot::slotPrimary;

	int dmg = 0;

	EQ::ItemInstance* weaponInst = GetInv().GetItem(slot);
	// const Item_Struct* weapon = nullptr;
	const EQ::ItemData* weapon = nullptr;
	if (weaponInst)
		weapon = weaponInst->GetItem();

	if (weapon)
	{
		// cheaters or GMs doing stuff
		if (weapon->ReqLevel > GetLevel())
			return dmg;

		if (!weaponInst->IsEquipable(GetBaseRace(), GetClass()))
			return dmg;

		if (GetLevel() < weapon->RecLevel)
			dmg = CastToClient()->CalcRecommendedLevelBonus(GetLevel(), weapon->RecLevel, weapon->Damage);
		else
			dmg = weapon->Damage;

		if (weapon->ElemDmgAmt && !defender->GetSpecialAbility(IMMUNE_MAGIC))
		{
			int eledmg = 0;

			if (GetLevel() < weapon->RecLevel)
				eledmg = CastToClient()->CalcRecommendedLevelBonus(GetLevel(), weapon->RecLevel, weapon->ElemDmgAmt);
			else
				eledmg = weapon->ElemDmgAmt;

			if (eledmg)
			{
				eledmg = CalcEleWeaponResist(eledmg, weapon->ElemDmgType, defender);
				dmg += eledmg;
			}
		}

		if (weapon->BaneDmgBody == defender->GetBodyType())
		{
			if (GetLevel() < weapon->RecLevel)
				dmg += CastToClient()->CalcRecommendedLevelBonus(GetLevel(), weapon->RecLevel, weapon->BaneDmgAmt);
			else
				dmg += weapon->BaneDmgAmt;
		}
		
		if (weapon->BaneDmgRace == defender->GetRace())
		{
			if (GetLevel() < weapon->RecLevel)
				dmg += CastToClient()->CalcRecommendedLevelBonus(GetLevel(), weapon->RecLevel, weapon->BaneDmgRaceAmt);
			else
				dmg += weapon->BaneDmgRaceAmt;
		}

		if (slot == EQ::invslot::slotRange && (GetInv().GetItem(EQ::invslot::slotRange)->IsType((EQ::item::ItemClass)5) || GetInv().GetItem(EQ::invslot::slotRange)->IsType((EQ::item::ItemClass)6)) && GetInv().GetItem(EQ::invslot::slotAmmo))
		{
			dmg += GetBaseDamage2(defender, EQ::invslot::slotAmmo);
		}
	}
	else if (slot == EQ::invslot::slotPrimary || slot == EQ::invslot::slotSecondary)
		dmg = GetHandToHandDamage();
	
	return dmg;
}

// decompile shows that weapon elemental damage resist uses a special function
// credit to demonstar
int Mob::CalcEleWeaponResist(int weaponDamage, int resistType, Mob *target)
{
	int resistValue = 0;

	switch (resistType)
	{
	case RESIST_FIRE:
		resistValue = target->GetFR();
		break;
	case RESIST_COLD:
		resistValue = target->GetCR();
		break;
	case RESIST_MAGIC:
		resistValue = target->GetMR();
		break;
	case RESIST_DISEASE:
		resistValue = target->GetDR();
		break;
	case RESIST_POISON:
		resistValue = target->GetPR();
		break;
	}

	if (resistValue > 200)
		return 0;

	int roll = zone->random.Int(1, 201) - resistValue;
	if (roll < 1)
		return 0;
	if (roll <= 99)
		return weaponDamage * roll / 100;
	else
		return weaponDamage;
}

int Client::GetDamageBonus()
{
	if (GetLevel() < 28 || !IsWarriorClass())
		return 0;

	int delay = 1;
	int bonus = 1 + (GetLevel() - 28) / 3;

	EQ::ItemInstance* weaponInst = GetInv().GetItem(EQ::invslot::slotPrimary);
	//const Item_Struct* weapon = nullptr;
	const EQ::ItemData* weapon = nullptr;
	if (weaponInst)
		weapon = weaponInst->GetItem();

	if (!weapon)
		delay = GetHandToHandDelay();
	else
		delay = weapon->Delay;

	if ( weapon && (weapon->ItemType == EQ::item::ItemType::ItemType2HSlash || weapon->ItemType == EQ::item::ItemType::ItemType2HBlunt || weapon->ItemType == EQ::item::ItemType::ItemType2HPiercing) )
	{
		if (delay <= 27)
			return bonus + 1;

		if (level > 29)
		{
			int level_bonus = (level - 30) / 5 + 1;
			if (level > 50)
			{
				level_bonus++;
				int level_bonus2 = level - 50;
				if (level > 67)
					level_bonus2 += 5;
				else if (level > 59)
					level_bonus2 += 4;
				else if (level > 58)
					level_bonus2 += 3;
				else if (level > 56)
					level_bonus2 += 2;
				else if (level > 54)
					level_bonus2++;
				level_bonus += level_bonus2 * delay / 40;
			}
			bonus += level_bonus;
		}
		if (delay >= 40)
		{
			int delay_bonus = (delay - 40) / 3 + 1;
			if (delay >= 45)
				delay_bonus += 2;
			else if (delay >= 43)
				delay_bonus++;
			bonus += delay_bonus;
		}
		return bonus;
	}
	return bonus;
}

// Checks for weapon (including ranged) immunity, and magic flagged armor (kicks, punches, bashes)
// slot argument should be one of the following: MainPrimary, MainSecondary, MainRange, MainAmmo, MainFeet, MainHands
bool Mob::IsImmuneToMelee(Mob* attacker, int slot)
{
	if (!attacker || GetInvul() || GetSpecialAbility(IMMUNE_MELEE))
		return true;

	if (slot != EQ::invslot::slotSecondary && slot != EQ::invslot::slotRange && slot != EQ::invslot::slotAmmo && slot != EQ::invslot::slotFeet && slot != EQ::invslot::slotHands)
		slot = EQ::invslot::slotPrimary;

	if (attacker->IsNPC() && slot != EQ::invslot::slotPrimary && slot != EQ::invslot::slotSecondary)
		slot = EQ::invslot::slotPrimary;

	EQ::ItemInstance* weaponInst = nullptr;
	//const Item_Struct* weapon = nullptr;
	const EQ::ItemData* weapon = nullptr;

	if (attacker->IsClient())
	{
		weaponInst = attacker->CastToClient()->GetInv().GetItem(slot);
		if (weaponInst)
			weapon = weaponInst->GetItem();
	}
	else if (attacker->IsNPC())
	{
		//uint32 weaponID = attacker->CastToNPC()->GetEquipment(slot == EQ::invslot::slotSecondary ? MaterialSecondary : MaterialPrimary);
		uint32 weaponID = 1;

		if (weaponID > 0)
			weapon = database.GetItem(weaponID);
	}

	bool magicWeapon = false;
	if (weapon)
	{
		if (weapon->Magic || attacker->spellbonuses.MagicWeapon || attacker->itembonuses.MagicWeapon)
			magicWeapon = true;
	}
	else if ((attacker->GetClass() == MONK || attacker->GetClass() == BEASTLORD) && attacker->GetLevel() > 29
		&& (slot == EQ::invslot::slotPrimary || slot == EQ::invslot::slotSecondary || slot == EQ::invslot::slotHands)
	)
		magicWeapon = true;
		
	if (!magicWeapon && GetSpecialAbility(IMMUNE_MELEE_NONMAGICAL))
	{
		if (attacker->IsNPC() && !attacker->GetSpecialAbility(SPECATK_MAGICAL) && attacker->GetLevel() < MAGIC_ATTACK_LEVEL)
		{
			return true;
		}
		else if (attacker->IsClient())
		{
			if ((attacker->GetClass() == MONK || attacker->GetClass() == BEASTLORD)
				&& (slot == EQ::invslot::slotPrimary || slot == EQ::invslot::slotSecondary || slot == EQ::invslot::slotHands))
			{
				EQ::ItemInstance* gloves = attacker->CastToClient()->GetInv().GetItem(EQ::invslot::slotHands);

				if (!gloves || !gloves->GetItem()->Magic)
					return true;
			}
			else
				return true;
		}
	}

	// don't think there are weapons that are pure elemental damage, but handling them anyway
	if (weapon && !weapon->Damage && weapon->ElemDmgAmt && GetSpecialAbility(IMMUNE_MAGIC))
		return true;

	if (GetSpecialAbility(IMMUNE_MELEE_EXCEPT_BANE))
	{
		if (attacker->IsClient())
		{
			// Use primary hand weapon to check for bane immunity on special attacks
			if (slot != EQ::invslot::slotPrimary && slot != EQ::invslot::slotSecondary && slot != EQ::invslot::slotRange)
			{
				weapon = nullptr;
				weaponInst = attacker->CastToClient()->GetInv().GetItem(EQ::invslot::slotPrimary);
				if (weaponInst)
					weapon = weaponInst->GetItem();
			}

			if (!weapon || (weapon->BaneDmgBody != GetBodyType() && weapon->BaneDmgRace != GetRace()))
				return true;
		}
		else
		{
			if (!attacker->GetSpecialAbility(SPECATK_BANE)				
				&& (!weapon || (weapon->BaneDmgBody != GetBodyType() && weapon->BaneDmgRace != GetRace()))
			)
				return true;
		}
	}

	return false;
}

bool Mob::AvoidDamage2(Mob* attacker, int32 &damage, bool noRiposte, bool isRangedAttack)
{
	/* solar: called when a mob is attacked, does the checks to see if it's a hit
	* and does other mitigation checks. 'this' is the mob being attacked.
	*
	* special return values:
	* -1 - block
	* -2 - parry
	* -3 - riposte
	* -4 - dodge
	*
	*/
	
	
	// skip if client target is sitting
	if (IsClient() && CastToClient()->sitting_for_attack)
	{
		return false;
	}
	
	Mob *defender = this;

	bool InFront = attacker->InFrontMob(this, attacker->GetX(), attacker->GetY());

	// block
	if (GetSkill(EQ::skills::SkillBlock))
	{
		if (IsClient())
		{
			//CastToClient()->CheckIncreaseSkill(EQ::skills::SkillBlock, attacker, zone->skill_difficulty[EQ::skills::SkillBlock].difficulty);
			CastToClient()->CheckIncreaseSkill(EQ::skills::SkillBlock, attacker, -10);
		}

			// check auto discs ... I guess aa/items too :P
		if (spellbonuses.IncreaseBlockChance == 10000 || aabonuses.IncreaseBlockChance == 10000 ||
			itembonuses.IncreaseBlockChance == 10000) {
			damage = DMG_BLOCKED;
			return true;
		}
		int chance = GetSkill(EQ::skills::SkillBlock) + 100;
		chance += (chance * (aabonuses.IncreaseBlockChance + spellbonuses.IncreaseBlockChance + itembonuses.IncreaseBlockChance)) / 100;
		chance /= 25;

		if (zone->random.Roll(chance)) {
			damage = DMG_BLOCKED;
			return true;
		}
	}

	// parry
	if (GetSkill(EQ::skills::SkillParry) && InFront && !isRangedAttack)
	{
		if (IsClient())
		{
			//CastToClient()->CheckIncreaseSkill(EQ::skills::SkillParry, attacker, zone->skill_difficulty[EQ::skills::SkillParry].difficulty);
			CastToClient()->CheckIncreaseSkill(EQ::skills::SkillParry, attacker, -10);
		}

		// check auto discs ... I guess aa/items too :P
		if (spellbonuses.ParryChance == 10000 || aabonuses.ParryChance == 10000 || itembonuses.ParryChance == 10000) {
			damage = DMG_PARRIED;
			return true;
		}
		int chance = GetSkill(EQ::skills::SkillParry) + 100;
		chance += (chance * (aabonuses.ParryChance + spellbonuses.ParryChance + itembonuses.ParryChance)) / 100;
		chance /= 50;		// this is 45 in modern EQ.  Old EQ logs parsed to a lower parry rate, so raising this

		if (zone->random.Roll(chance)) {
			damage = DMG_PARRIED;
			return true;
		}
	}

	// riposte
	if (!noRiposte && !isRangedAttack && GetSkill(EQ::skills::SkillRiposte) && InFront)
	{
		bool cannotRiposte = false;

		if (IsClient())
		{
			EQ::ItemInstance* weapon;
			weapon = CastToClient()->GetInv().GetItem(EQ::invslot::slotPrimary);

			if (weapon != nullptr && !weapon->IsWeapon())
			{
				cannotRiposte = true;
			}
			else
			{
				//CastToClient()->CheckIncreaseSkill(EQ::skills::SkillRiposte, attacker, zone->skill_difficulty[EQ::skills::SkillRiposte].difficulty);
				CastToClient()->CheckIncreaseSkill(EQ::skills::SkillRiposte, attacker, -10);
			}
		}

		// riposting ripostes is possible, but client attacks become unripable while under a rip disc
		if (attacker->IsEnraged() ||
			(attacker->IsClient() && (attacker->aabonuses.RiposteChance + attacker->spellbonuses.RiposteChance + attacker->itembonuses.RiposteChance) >= 10000)
		)
			cannotRiposte = true;

		if (!cannotRiposte)
		{
			if (IsEnraged() || spellbonuses.RiposteChance == 10000 || aabonuses.RiposteChance == 10000 || itembonuses.RiposteChance == 10000)
			{
				damage = DMG_RIPOSTED;
				return true;
			}

			int chance = GetSkill(EQ::skills::SkillRiposte) + 100;
			chance += (chance * (aabonuses.RiposteChance + spellbonuses.RiposteChance + itembonuses.RiposteChance)) / 100;
			chance /= 55;		// this is 50 in modern EQ.  Old EQ logs parsed to a lower parry rate, so raising this

			if (chance > 0 && zone->random.Roll(chance)) { // could be <0 from offhand stuff
				damage = DMG_RIPOSTED;
				return true;
			}
		}
	}

	// dodge
	if (GetSkill(EQ::skills::SkillDodge) && InFront)
	{
		if (IsClient())
		{
			//CastToClient()->CheckIncreaseSkill(EQ::skills::SkillDodge, attacker, zone->skill_difficulty[EQ::skills::SkillDodge].difficulty);
			CastToClient()->CheckIncreaseSkill(EQ::skills::SkillDodge, attacker, -10);
		}

		// check auto discs ... I guess aa/items too :P
		if (spellbonuses.DodgeChance == 10000 || aabonuses.DodgeChance == 10000 || itembonuses.DodgeChance == 10000) {
			damage = DMG_DODGED;
			return true;
		}
		int chance = GetSkill(EQ::skills::SkillDodge) + 100;
		chance += (chance * (aabonuses.DodgeChance + spellbonuses.DodgeChance + itembonuses.DodgeChance)) / 100;
		chance /= 45;

		if (zone->random.Roll(chance)) {
			damage = DMG_DODGED;
			return true;
		}
	}

	return false;
}

// returns true on hit
bool Mob::AvoidanceCheck(Mob* attacker, EQ::skills::SkillType skillinuse)
{
	Mob *defender = this;

	if (IsClient() && CastToClient()->sitting_for_attack)
	{
		return true;
	}

	int toHit = attacker->GetToHit(skillinuse);
	int avoidance = defender->GetAvoidance();
	int percentMod = 0;
	
	Log(Logs::Detail, Logs::Attack, "AvoidanceCheck: %s attacked by %s;  Avoidance: %i  To-Hit: %i", defender->GetName(), attacker->GetName(), avoidance, toHit);

	// Hit Chance percent modifier
	// Disciplines: Evasive, Precision, Deadeye, Trueshot, Charge
	percentMod = attacker->itembonuses.HitChanceEffect[skillinuse] +
		attacker->spellbonuses.HitChanceEffect[skillinuse] +
		attacker->aabonuses.HitChanceEffect[skillinuse] +
		attacker->itembonuses.HitChanceEffect[EQ::skills::HIGHEST_SKILL + 1] +
		attacker->spellbonuses.HitChanceEffect[EQ::skills::HIGHEST_SKILL + 1] +
		attacker->aabonuses.HitChanceEffect[EQ::skills::HIGHEST_SKILL + 1];
		
	Log(Logs::General, Logs::Attack, "Attacker Bonus Chance to Hit: %i%%", percentMod);

	// Avoidance chance percent modifier
	// Disciplines: Evasive, Precision, Voiddance, Fortitude
	//percentMod -= (defender->spellbonuses.AvoidMeleeChanceEffect + defender->itembonuses.AvoidMeleeChanceEffect);
	percentMod -= (defender->spellbonuses.AvoidMeleeChanceEffect + defender->itembonuses.AvoidMeleeChanceEffect + defender->aabonuses.AvoidMeleeChanceEffect);
	
	Log(Logs::General, Logs::Attack, "Attacker and Defender Combined Bonus Chance to Hit: %i%%", percentMod);
	
	if (percentMod != 0)
	{
		if (skillinuse == EQ::skills::SkillArchery && percentMod > 0)
			percentMod -= static_cast<int>(static_cast<float>(percentMod) * RuleR(Combat, ArcheryHitPenalty));

		Log(Logs::Detail, Logs::Attack, "Modified chance to hit: %i%%", percentMod);

		if (percentMod > 0)
		{
			if (zone->random.Roll(percentMod))
			{
				Log(Logs::Detail, Logs::Attack, "Modified Hit");
				return true;
			}
		}
		else
		{
			Log(Logs::General, Logs::Attack, "Trying miss based on AvoidMeleeChanceEffect");
			if (zone->random.Roll(-percentMod))
			{
				Log(Logs::Detail, Logs::Attack, "Modified Miss");
				return false;
			}
		}
	}
	
	// Classic Melee Boost
	uint32 classbit = GetPlayerClassBit(attacker->GetClass());
	uint32 meleehybridbitmask = 477;
	uint32 puremeleebitmask = 321;
	uint32 hybridbitmask = 156;
	uint32 attoff = attacker->GetSkill(EQ::skills::SkillOffense);
	uint32 targdef = GetSkill(EQ::skills::SkillDefense);
	bool ispvp = attacker->IsClient() && IsClient();
	
	if (ispvp && (meleehybridbitmask & classbit) && RuleB(Combat, DexAgiHitMod))
	{
		int dex = attacker->GetDEX();
		int agi = GetAGI();
		float hitmod = 1.00;
		if (dex > agi)
		{
			float quotient = static_cast<float>(dex) / static_cast<float>(agi);
			if (quotient > 1.50)
				quotient = 1.50;
			hitmod += (quotient - 1.00) * 0.30;
		}
		else if (agi > dex)
		{
			float quotient = static_cast<float>(agi) / static_cast<float>(dex);
			if (quotient > 1.50)
				quotient = 1.50;
			hitmod -= (quotient - 1.00) * 0.10;
		}
		Log(Logs::Detail, Logs::Attack, "DEX/AGI hitmod: %f - DEX: %d - AGI: %d", hitmod, dex, agi);
		toHit = static_cast<int>(static_cast<float>(toHit) * hitmod);
	}

	// This produces precise output.  Don't change this unless you have Sony's actual code
	double hitChance;
	toHit += 10;
	avoidance += 10;

	if (toHit * 1.21 > avoidance)
	{
		hitChance = 1.0 - avoidance / (toHit * 1.21 * 2.0);
	}
	else
	{
		hitChance = toHit * 1.21 / (avoidance * 2.0);
	}

	if (ispvp && (classbit & meleehybridbitmask))
	{
		// flat 10% increased hit chance for pure melees
		if (classbit & puremeleebitmask)
			hitChance += RuleR(Combat, PureMeleeHitBoost);
		// flat 5% increased hit chance for hybrids
		else if (classbit & hybridbitmask)
			hitChance += RuleR(Combat, HybridHitBoost);
		
		// flat 5% increase hit chance for off > def
		if (attoff > targdef)
		{
			hitChance += RuleR(Combat, OffenseDefenseHitBoost);
			// further flat 4% hit chance for significant off-def gap
			if (attoff - targdef > targdef / 3)
				hitChance += RuleR(Combat, OffenseDefenseWideHitBoost);
		}
	}

	if (zone->random.Real(0.0, 1.0) < hitChance)
	{
		Log(Logs::Detail, Logs::Attack, "Hit;  Hit chance was %0.1f%%", hitChance*100);
		return true;
	}

	if (IsClient() && attacker->IsNPC())
	{
		//CastToClient()->CheckIncreaseSkill(SkillDefense, attacker, zone->skill_difficulty[SkillDefense].difficulty);
		CastToClient()->CheckIncreaseSkill(EQ::skills::SkillDefense, attacker, -12);
	}

	Log(Logs::Detail, Logs::Attack, "Miss;  Hit chance was %0.1f%%", hitChance * 100);
	return false;
}

int Mob::GetToHit(EQ::skills::SkillType skill)
{
	int accuracy = 0;
	int toHit = 7 + GetSkill(EQ::skills::SkillOffense) + GetSkill(skill);

	if (IsClient())
	{
		accuracy = itembonuses.Accuracy[EQ::skills::HIGHEST_SKILL + 1] +
			spellbonuses.Accuracy[EQ::skills::HIGHEST_SKILL + 1] +
			aabonuses.Accuracy[EQ::skills::HIGHEST_SKILL + 1] +
			aabonuses.Accuracy[skill] +
			itembonuses.HitChance; //Item Mod 'Accuracy'

		if (GetClass() == WARRIOR && CastToClient()->IsBerserk())
		{
			toHit += 2 * GetLevel() / 5;
		}

		// taken from a client decompile (credit: demonstar)
		int drunkValue = CastToClient()->m_pp.intoxication / 2;
		if (drunkValue > 20)
		{
			int drunkReduction = 110 - drunkValue;
			if (drunkReduction > 100)
				drunkReduction = 100;
			toHit = toHit * drunkReduction / 100;
		}
	}
	else
	{
		accuracy = CastToNPC()->GetAccuracyRating();	// database value
		if (GetLevel() < 3)
			accuracy += 2;		// level 1 and 2 NPCs parsed a few points higher than expected
	}

	toHit += accuracy;
	return toHit;
}

// These are fairly accurate estimates based on many parsed Live logs
// NPC defense skill and agility values are unknowable, so we estimate avoidance AC based on miss rates
int Mob::GetAvoidance()
{
	int level = GetLevel();
	int avoidance = level * 9 + 5;

	if (level <= 50 && avoidance > 400)
		avoidance = 400;
	else if (avoidance > 460)
		avoidance = 460;

	// this is how Live does it for PCs and NPCs.  AK might have (likely) been different.  Can't know how AK did it.
	// but the difference is so small nobody would notice
	avoidance += (spellbonuses.AGI + itembonuses.AGI) * 22 / 100;
	//avoidance += bonusAvoidance;
	//avoidance += avoidance_rating;
	// TAKP source has this in mob data instead of just NPC
	if (avoidance < 1)
		avoidance = 1;

	return avoidance;
}

bool Mob::TryFinishingBlow2(Mob *defender, EQ::skills::SkillType skillinuse, uint32 dmgBonus)
{
	if (defender && !defender->IsClient() && defender->GetHPRatio() < 10 && defender->IsFleeing())
	{
		uint32 FB_Dmg = std::max(32000, aabonuses.FinishingBlow[1]);
		uint32 FB_Level = aabonuses.FinishingBlowLvl[0];

		//Proc Chance value of 500 = 5%
		int32 ProcChance = (aabonuses.FinishingBlow[0] + spellbonuses.FinishingBlow[0] + spellbonuses.FinishingBlow[0])/10;

		if (FB_Level && FB_Dmg && (defender->GetLevel() < FB_Level) && (ProcChance >= zone->random.Int(0, 1000)))
		{
			// was changed to DamageMessages - maybe should be something else
			entity_list.FilteredMessageCloseString(this, false, RuleI(Range, DamageMessages),
				Chat::MeleeCrit, FilterMeleeCrits, FINISHING_BLOW, 
				GetName());
			DoSpecialAttackDamage(defender, skillinuse, 1, FB_Dmg + dmgBonus);
			return true;
		}
	}
	return false;
}

// For both Clients and NPCs.  Sony calls client weapon damage and innate NPC damage 'base damage'
// NPC base damage is essentially DI * 10.  Special skills have their own base damage
// All melee, archery and throwing damage should pass through here
// For reference, NPC damage is: minHit = DB + DI*1; maxHit = DB + DI*20.  Clients do the same, but get a multiplier after it
int Mob::CalcMeleeDamage(Mob* defender, int baseDamage, EQ::skills::SkillType skill)
{
	if (!defender || !baseDamage)
		return 0;

	// ranged physical damage does half that of melee
	if ((skill == EQ::skills::SkillArchery || skill == EQ::skills::SkillThrowing) && baseDamage > 1)
		baseDamage /= 2;

	int offense = GetOffense(skill);

	// mitigation roll
	int roll = RollD202(offense, defender->GetMitigation());
	
	if (defender->IsClient() && defender->CastToClient()->sitting_for_attack)
		roll = 20;
	
	// SE_MinDamageModifier[186] for disciplines: Fellstrike, Innerflame, Duelist, Bestial Rage
	// min hit becomes 4 x weapon damage + 1 x damage bonus
	int minHit = baseDamage * GetMeleeMinDamageMod_SE(skill) / 100;
	

	// Jeremy Change
	if (minHit < baseDamage && IsClient())
		minHit = baseDamage;


	// SE_DamageModifier[185] for disciplines: Aggressive, Ashenhand, Bestial Rage, Defensive, Duelist,
	//                                         Fellstrike, Innerflame, Silentfist, Thunderkick
	baseDamage += baseDamage * GetMeleeDamageMod_SE(skill) / 100;

	// SE_MeleeMitigation[168] for disciplines: Defensive (-50), Stonestance & Protective Spirit (-90)
	//											Aggressive (+50)
	
	// placed in NPC::Attack2( now
	//baseDamage += baseDamage * defender->GetSpellBonuses().MeleeMitigationEffect / 100;

	if (defender->IsClient() && IsPet() && GetOwner()->IsClient()) {
		// pets do reduced damage to clients in pvp
		// baseDamage /= 2;
		// baseDamage = baseDamage * RuleI(World, PVPPetDamageMitigation) / 100;
	}

	int damage = (roll * baseDamage + 5) / 10;
	if (damage < minHit) damage = minHit;
	if (damage < 1)
		damage = 1;

	if (IsClient())
		CastToClient()->RollDamageMultiplier2(offense, damage);
	
	return damage;
}

/*	This will ignore the database AC value for NPCs under level 52 or so and calculate a value instead.
	Low level NPC mitigation estimates parsed to highly predictable and uniform values, and the AC value
	is very sensitive to erroneous entries, which means entering the wrong value in the database will
	result in super strong or weak NPCs, so it seems wiser to hardcode it.

	Most NPCs level 50+ have ~200 mit AC.  Raid bosses have more. (anywhere from 200-1200)  This uses the
	database AC value if it's higher than 200 and the default calcs to 200.

	Note that the database AC values are the computed estimates from parsed logs, so it factors in AC from
	the defense skill+agility.  If NPC data is ever leaked in the future then Sony's AC values will likely
	be lower than what the AC values in our database are because of this, and this algorithm will need to
	be altered to add in AC from defense skill and agility.
*/
int Mob::GetMitigation()
{
	int mit;

	if (IsSummonedClientPet())
	{		
		mit = GetAC();
	}
	else
	{
		if (GetLevel() < 15)
		{
			mit = GetLevel() * 3;

			if (GetLevel() < 3)
				mit += 2;
		}
		else
		{
			/*
			if (zone->GetZoneExpansion() == PlanesEQ)
				mit = 200;
			else
			*/
				mit = GetLevel() * 41 / 10 - 15;
		}

		if (mit > 200)
			mit = 200;

		if (mit == 200 && GetAC() > 200)
			mit = GetAC();

		mit += itembonuses.AC + spellbonuses.AC / 4;
		if (mit < 1)
			mit = 1;
	}

	return mit;
}

// This returns the mitigation portion of the client AC value
// this is accurate and based on a Sony developer post
// See https://forums.daybreakgames.com/eq/index.php?threads/ac-vs-acv2.210028/
// ignoreCap set true will ignore the AC softcap and anti-twink cap and is only intended to
// compare output with the client's displayed AC value
int Client::GetMitigation(bool ignoreCap)
{
	int32 acSum = itembonuses.AC;
	uint8 playerClass = GetClass();
	uint8 level = GetLevel();
	
	acSum = 4 * acSum / 3;

	// anti-twink
	if (!ignoreCap && level < 50 && acSum > (level * 26 + 25))
	{
		acSum = level * 26 + 25;
	}

	if (playerClass == MONK)
	{
		int32 hardcap, softcap;

		if (level < 15)
		{
			hardcap = 30;
			softcap = 14;
		}
		else if (level <= 29)
		{
			hardcap = 32;
			softcap = 15;
		}
		else if (level <= 44)
		{
			hardcap = 34;
			softcap = 16;
		}
		else if (level <= 50)
		{
			hardcap = 36;
			softcap = 17;
		}
		else if (level <= 54)
		{
			hardcap = 38;
			softcap = 18;
		}
		else if (level <= 59)
		{
			hardcap = 40;
			softcap = 20;
		}
		else if (level <= 61)
		{
			hardcap = 45;
			softcap = 24;
		}
		else if (level <= 63)
		{
			hardcap = 47;
			softcap = 24;
		}
		else if (level <= 64)
		{
			hardcap = 50;
			softcap = 24;
		}
		else
		{
			hardcap = 53;
			softcap = 24;
		}

		int32 weight = GetWeight() / 10;
		double acBonus = level + 5.0;

		if (weight <= softcap)
		{
			acSum += static_cast<int32>(acBonus * 4.0 / 3.0);
		}
		else if (weight > hardcap + 1)
		{
			double penalty = level + 5.0;
			double multiplier = (weight - (hardcap - 10)) / 100.0;
			if (multiplier > 1.0) multiplier = 1.0;
			penalty = 4.0 * penalty / 3.0;
			penalty = multiplier * penalty;

			acSum -= static_cast<int32>(penalty);
		}
		else if (weight > softcap)
		{
			double reduction = (weight - softcap) * 6.66667;
			if (reduction > 100.0) reduction = 100.0;
			reduction = (100.0 - reduction) / 100.0;
			acBonus *= reduction;
			if (acBonus < 0.0) acBonus = 0.0;
			acBonus = 4.0 * acBonus / 3.0;

			acSum += static_cast<int32>(acBonus);
		}

	}
	else if (playerClass == ROGUE)
	{
		if (level > 30 && GetAGI() > 75)
		{
			int32 levelScaler = level - 26;
			int32 acBonus = 0;

			if (GetAGI() < 80)
			{
				acBonus = levelScaler / 4;
			}
			else if (GetAGI() < 85)
			{
				acBonus = levelScaler * 2 / 4;
			}
			else if (GetAGI() < 90)
			{
				acBonus = levelScaler * 3 / 4;
			}
			else if (GetAGI() < 100)
			{
				acBonus = levelScaler * 4 / 4;
			}
			else
			{
				acBonus = levelScaler * 5 / 4;
			}

			if (acBonus > 12) acBonus = 12;

			acSum += acBonus;
		}
	}
	else if (playerClass == BEASTLORD)
	{
		if (level > 10)
		{
			int32 levelScaler = level - 6;
			int32 acBonus = 0;

			if (GetAGI() < 80)
			{
				acBonus = levelScaler / 5;
			}
			else if (GetAGI() < 85)
			{
				acBonus = levelScaler * 2 / 5;
			}
			else if (GetAGI() < 90)
			{
				acBonus = levelScaler * 3 / 5;
			}
			else if (GetAGI() < 100)
			{
				acBonus = levelScaler * 4 / 5;
			}
			else
			{
				acBonus = levelScaler * 5 / 5;
			}

			if (acBonus > 16) acBonus = 16;

			acSum += acBonus;
		}
	}
	if (GetBaseRace() == IKSAR)
	{
		if (level < 10)
		{
			acSum += 10;
		}
		else if (level > 35)
		{
			acSum += 35;
		}
		else
		{
			acSum += level;
		}
	}

	if (acSum < 0)
		acSum = 0;

	int32 defense = GetSkill(EQ::skills::SkillDefense);
	if (defense > 0)
	{
		if (playerClass == WIZARD || playerClass == NECROMANCER || playerClass == ENCHANTER || playerClass == MAGICIAN)
		{
			acSum += defense / 2;
		}
		else
		{
			acSum += defense / 3;
		}
	}

	int spellACDivisor = 4;
	if (playerClass == WIZARD || playerClass == MAGICIAN || playerClass == NECROMANCER || playerClass == ENCHANTER)
	{
		spellACDivisor = 3;
	}
	acSum += (spellbonuses.AC / spellACDivisor);

	if (GetAGI() > 70)
		acSum += GetAGI() / 20;

	if (acSum < 0)
		acSum = 0;

	int32 softcap;

	// the AC softcap values and logic were taken from Demonstar55's client decompile
	switch (playerClass)
	{
		case WARRIOR:
		{
			softcap = 430;
			break;
		}
		case PALADIN:
		case SHADOWKNIGHT:
		case CLERIC:
		case BARD:
		{
			softcap = 403;
			break;
		}
		case RANGER:
		case SHAMAN:
		{
		   softcap = 375;
		   break;
		}
		case MONK:
		{
			softcap = 315;
			break;
		}
		default:
		{
			softcap = 350;		// dru, rog, wiz, ench, nec, mag, bst
		}
	}

	// Combat Stability AA - this raises the softcap
	softcap += aabonuses.CombatStability * softcap / 100;

	const EQ::ItemInstance *inst = m_inv.GetItem(EQ::invslot::slotSecondary);
	if (inst)
	{
		if (inst->GetItem()->ItemType == EQ::item::ItemTypeShield)
		{
			softcap += inst->GetItem()->AC;
		}
	}

	if (!ignoreCap && acSum > softcap)
	{
		if (level < 50)
		{
			return softcap;		// it's hard < level 50
		}

		int32 overcap = acSum - softcap;
		int32 returns = 20;					// CLR, DRU, SHM, NEC, WIZ, MAG, ENC

		if (playerClass == WARRIOR)
		{
			if (level <= 61)
			{
				returns = 5;
			}
			else if (level <= 63)
			{
				returns = 4;
			}
			else
			{
				returns = 3;
			}
		}
		else if (playerClass == PALADIN || playerClass == SHADOWKNIGHT)
		{
			if (level <= 61)
			{
				returns = 6;
			}
			else if (level <= 63)
			{
				returns = 5;
			}
			else
			{
				returns = 4;
			}
		}
		else if (playerClass == BARD)
		{
			if (level <= 61)
			{
				returns = 8;
			}
			else if (level <= 63)
			{
				returns = 7;
			}
			else
			{
				returns = 6;
			}
		}
		else if (playerClass == MONK || playerClass == ROGUE)
		{
			if (level <= 61)
			{
				returns = 20;
			}
			else if (level == 62)
			{
				returns = 18;
			}
			else if (level == 63)
			{
				returns = 16;
			}
			else if (level == 64)
			{
				returns = 14;
			}
			else
			{
				returns = 12;
			}
		}
		else if (playerClass == RANGER || playerClass == BEASTLORD)
		{
			if (level <= 61)
			{
				returns = 10;
			}
			else if (level == 62)
			{
				returns = 9;
			}
			else if (level == 63)
			{
				returns = 8;
			}
			else
			{
				returns = 7;
			}
		}

		acSum = softcap + overcap / returns;
	}

	return acSum;
}

// This will provide reasonable estimates for NPC offense.  based on many parsed logs.
// This ignores NPC strength values in the database for now.  Parsing strength for all
// NPCs is unfeasible
int Mob::GetOffense(EQ::skills::SkillType skill)
{
	int offense = 0;
	int baseOffense = level * 55 / 10 - 4;
	if (baseOffense > 320)
		baseOffense = 320;

	int baseStrOffense = 0;

	if (GetLevel() > 29)
	{
		baseStrOffense = GetLevel() * 2 - 40;

		/* COMMENT OUT FOR NOW
		if (!IsSummonedClientPet() && zone->GetZoneExpansion() == PlanesEQ)
		{
			baseStrOffense += 20;
		}
		*/
	}
	else if (GetLevel() > 5)
	{
		baseStrOffense = GetLevel() / 2 + 1;
	}
	else
	{
		baseStrOffense = (GetLevel() * 5) - baseOffense;
	}

	offense = baseOffense + baseStrOffense;

	if (IsSummonedClientPet() && GetOwner())
	{
		offense = GetSkill(skill);

		if (GetOwner()->GetClass() == MAGICIAN)
			offense = offense * 125 / 100;
		else if (GetOwner()->GetClass() == NECROMANCER)
			offense = offense * 115 / 100;
		else if (GetOwner()->GetClass() == BEASTLORD)
			offense = offense * 110 / 100;
	}

	offense += (itembonuses.STR + spellbonuses.STR) * 2 / 3;
	if (!IsSummonedClientPet() && offense < baseOffense)
		offense = baseOffense;

	offense += ATK + spellbonuses.ATK;
	if (offense < 1)
		offense = 1;

	return offense;
}

// This is one half of the atk value displayed in clients
// This is accurate and based on a client decompile done by demonstar
int Client::GetOffense(EQ::skills::SkillType skill)
{
	int statBonus;

	if (skill == EQ::skills::SkillArchery || skill == EQ::skills::SkillThrowing)
	{
		statBonus = GetDEX();
	}
	else
	{
		statBonus = GetSTR();
	}

	int offense = GetSkill(skill) + spellbonuses.ATK + itembonuses.ATK + (statBonus > 75 ? ((2 * statBonus - 150) / 3) : 0);
	if (offense < 1)
		offense = 1;

	if (GetClass() == RANGER && GetLevel() > 54)
	{
		offense = offense + GetLevel() * 4 - 216;
	}
	
	return offense;
}

// minBase == 0 will skip the minimum base damage check
void Mob::TryCriticalHit2(Mob *defender, uint16 skill, int32 &damage, int32 minBase, int32 damageBonus)
{
	if (damage < 1)
		return;
	if (damageBonus > damage)		// damage should include the bonus already, but calcs need the non-bonus portion
		damageBonus = damage;

	float critChance = 0.0f;
	bool isBerserk = false;
	bool undeadTarget = false;

	//1: Try Slay Undead
	if (defender && (defender->GetBodyType() == BT_Undead ||
		defender->GetBodyType() == BT_SummonedUndead || defender->GetBodyType() == BT_Vampire))
	{
		undeadTarget = true;

		// these were added together in a december 2004 patch.  before then it was probably this, but not 100% sure
		int32 SlayRateBonus = std::max(aabonuses.SlayUndead[0], spellbonuses.SlayUndead[0]);

		if (SlayRateBonus)
		{
			float slayChance = static_cast<float>(SlayRateBonus) / 10000.0f;
			Log(Logs::General, Logs::Combat, "%s trying Slay Undead - chance: %f", GetCleanName(), slayChance);
			if (zone->random.Roll(slayChance))
			{
				int32 slayDmgBonus = std::max(aabonuses.SlayUndead[1], spellbonuses.SlayUndead[1]);
				damage = ((damage - damageBonus + 6) * slayDmgBonus) / 100 + damageBonus;

				int minSlay = (minBase + 5) * slayDmgBonus / 100 + damageBonus;
				if (damage < minSlay)
					damage = minSlay;

				if (GetGender() == 1) // female
					entity_list.FilteredMessageCloseString(this, false, RuleI(Range, DamageMessages),
						Chat::MeleeCrit, FilterMeleeCrits, FEMALE_SLAYUNDEAD,
						GetCleanName(), itoa(damage));
				else // males and neuter I guess
					entity_list.FilteredMessageCloseString(this, false, RuleI(Range, DamageMessages),
						Chat::MeleeCrit, FilterMeleeCrits, MALE_SLAYUNDEAD,
						GetCleanName(), itoa(damage));
				return;
			}
		}
	}
	
	//2: Try Melee Critical
	if (IsClient())
	{
		// Combat Fury and Fury of the Ages AAs
		//int critChanceMult = aabonuses.CriticalHitChance;
		int critChanceMult = GetCriticalChanceBonus(skill);

		critChance += RuleI(Combat, ClientBaseCritChance);
		float overCap = 0.0f;
		if (GetDEX() > 255)
			overCap = static_cast<float>(GetDEX() - 255) / 400.0f;

		// not used in anything, but leaving for custom servers I guess
		if (spellbonuses.BerserkSPA || itembonuses.BerserkSPA || aabonuses.BerserkSPA)
			isBerserk = true;

		if (GetClass() == WARRIOR && GetLevel() >= 12)
		{
			if (IsBerserk())
				isBerserk = true;

			critChance += 0.5f + static_cast<float>(std::min(GetDEX(), 255)) / 90.0f + overCap;
		}
		else if (skill == EQ::skills::SkillArchery && GetClass() == RANGER && GetLevel() > 16)
		{
			critChance += 1.35f + static_cast<float>(std::min(GetDEX(), 255)) / 34.0f + overCap * 2;
		}
		else if (GetClass() != WARRIOR && critChanceMult)
		{
			critChance += 0.275f + static_cast<float>(std::min(GetDEX(), 255)) / 150.0f + overCap;
		}

		if (critChanceMult)
			critChance += critChance * static_cast<float>(critChanceMult) / 100.0f;

		// this is cleaner hardcoded due to the way bonuses work and holyforge crit rate is a max()
		uint8 activeDisc = CastToClient()->GetActiveDisc();

		if (activeDisc == disc_defensive)
			critChance = 0.0f;
		else if (activeDisc == disc_mightystrike)
			critChance = 100.0f;
		else if (activeDisc == disc_holyforge && undeadTarget && critChance < (spellbonuses.CriticalHitChance[EQ::skills::HIGHEST_SKILL + 1] / 100.0f))
			critChance = static_cast<float>(spellbonuses.CriticalHitChance[EQ::skills::HIGHEST_SKILL + 1] / 100.0f) / 100.0f;
	}

	int deadlyChance = 0;
	int deadlyMod = 0;

	if (skill == EQ::skills::SkillThrowing && GetClass() == ROGUE && GetSkill(EQ::skills::SkillThrowing) >= 65) {
		critChance += RuleI(Combat, RogueCritThrowingChance);
		deadlyChance = RuleI(Combat, RogueDeadlyStrikeChance);
		deadlyMod = RuleI(Combat, RogueDeadlyStrikeMod);
	}

	if (critChance > 0)
	{
		critChance /= 100.0f;
		
		Log(Logs::General, Logs::Combat, "%s trying Crit Roll - chance: %f", GetCleanName(), critChance);
		if (zone->random.Roll(critChance))
		{
			int32 critMod = 17;
			bool crip_success = false;
			int32 cripplingBlowChance = spellbonuses.CrippBlowChance;		// Holyforge Discipline
			int32 minDamage = 0;

			if (cripplingBlowChance || isBerserk)
			{
				if (isBerserk || (cripplingBlowChance && zone->random.Roll(cripplingBlowChance)))
				{
					critMod = 29;
					crip_success = true;
				}
			}

			if (minBase)
				minDamage = (minBase * critMod + 5) / 10 + 8 + damageBonus;

			damage = ((damage - damageBonus) * critMod + 5) / 10 + 8 + damageBonus;
			if (crip_success)
			{
				damage += 2;
				minDamage += 2;
			}
			if (minBase && minDamage > damage)
				damage = minDamage;

			bool deadlySuccess = false;
			if (deadlyChance && zone->random.Roll(static_cast<float>(deadlyChance) / 100.0f))
			{
				if (BehindMob(defender, GetX(), GetY()))
				{
					damage *= deadlyMod;
					deadlySuccess = true;
				}
			}

			// sanity check; 1 damage crits = an error somewhere
			if (damage > 1000000 || damage < 0)
				damage = 1;

			if (crip_success)
			{
				entity_list.FilteredMessageCloseString(this, false, RuleI(Range, DamageMessages),
						Chat::MeleeCrit, FilterMeleeCrits, CRIPPLING_BLOW,
						GetCleanName(), itoa(damage));
				// Crippling blows also have a chance to stun
				//Kayen: Crippling Blow would cause a chance to interrupt for npcs < 55, with a staggers message.
				if (defender != nullptr)
				{
					if (defender->IsNPC() && defender->GetLevel() <= 55 && !defender->GetSpecialAbility(IMMUNE_STUN) && zone->random.Roll(85))
					{
						defender->Emote("staggers.");
						//defender->Stun(0, this);
						if (!(defender->GetBaseRace() == OGRE && !BehindMob(defender, GetX(), GetY())))
							defender->Stun(RuleI(Combat, CripplingBlowStunDuration));
					}
					else if (defender->IsClient())
					{
						defender->Emote("staggers.");
						//defender->Stun(0, this);
						if (!(defender->GetBaseRace() == OGRE && !BehindMob(defender, GetX(), GetY())))
							defender->Stun(RuleI(Combat, CripplingBlowStunDuration));
					}
				}
			}
			else if (deadlySuccess)
			{
				entity_list.FilteredMessageCloseString(this, false, RuleI(Range, DamageMessages),
						Chat::MeleeCrit, FilterMeleeCrits, DEADLY_STRIKE,
						GetCleanName(), itoa(damage));
			}
			else
			{
				entity_list.FilteredMessageCloseString(this, false, RuleI(Range, DamageMessages),
						Chat::MeleeCrit, FilterMeleeCrits, CRITICAL_HIT,
						GetCleanName(), itoa(damage));
			}
		}
	}

	// Discs
	if (defender && IsClient() && CastToClient()->HasInstantDisc(skill))
	{
		if (damage > 0)
		{
			if (skill == EQ::skills::SkillFlyingKick)
			{
				entity_list.FilteredMessageCloseString(this, false, RuleI(Range, DamageMessages),
					Chat::MeleeCrit, FilterMeleeCrits, THUNDEROUS_KICK,
					GetName(), itoa(damage));
			}
			else if (skill == EQ::skills::SkillEagleStrike)
			{
				entity_list.FilteredMessageCloseString(this, false, RuleI(Range, DamageMessages),
					Chat::MeleeCrit, FilterMeleeCrits, ASHEN_CRIT,
					GetName(), defender->GetCleanName());
			}
			else if (skill == EQ::skills::SkillDragonPunch)
			{
				uint32 stringid = SILENT_FIST_CRIT;
				if (GetRace() == IKSAR)
				{
					stringid = SILENT_FIST_TAIL;
				}

				entity_list.FilteredMessageCloseString(this, false, RuleI(Range, DamageMessages),
					Chat::MeleeCrit, FilterMeleeCrits, stringid,
					GetName(), defender->GetCleanName());
			}
		}

		if (damage != DMG_MISS)
		{
			CastToClient()->FadeDisc();
		}
	}
}

// the output of this function is precise and is based on the code from:
// https://forums.daybreakgames.com/eq/index.php?threads/progression-monks-we-have-work-to-do.229581/
uint32 Client::RollDamageMultiplier2(uint32 offense, int& damage)
{
	int rollChance = 51;
	int maxExtra = 210;
	int minusFactor = 105;

	if (GetClass() == MONK && level >= 65)
	{
		rollChance = 83;
		maxExtra = 300;
		minusFactor = 50;
	}
	else if (level >= 65 || (GetClass() == MONK && level >= 63))
	{
		rollChance = 81;
		maxExtra = 295;
		minusFactor = 55;
	}
	else if (level >= 63 || (GetClass() == MONK && level >= 60))
	{
		rollChance = 79;
		maxExtra = 290;
		minusFactor = 60;
	}
	else if (level >= 60 || (GetClass() == MONK && level >= 56))
	{
		rollChance = 77;
		maxExtra = 285;
		minusFactor = 65;
	}
	else if (level >= 56)
	{
		rollChance = 72;
		maxExtra = 265;
		minusFactor = 70;
	}
	else if (level >= 51 || GetClass() == MONK)
	{
		rollChance = 65;
		maxExtra = 245;
		minusFactor = 80;
	}

	int baseBonus = (offense - minusFactor) / 2;
	if (baseBonus < 10)
		baseBonus = 10;
	if (offense < 115)		// this is not in the Sony code paste, but a great many logs confirm this
		rollChance = 0;
		
	Mob* targ = GetTarget();
	bool target_sitting = targ && targ->IsClient() && targ->CastToClient()->sitting_for_attack;

	if (zone->random.Roll(rollChance) || target_sitting)
	{
		uint32 roll;

		roll = zone->random.Int(0, baseBonus) + 100;
		if (roll > maxExtra)
			roll = maxExtra;
		
		if (target_sitting)
			roll = maxExtra;

		damage = damage * roll / 100;

		if (level >= 55 && damage > 1 && IsWarriorClass())
			damage++;

		return roll;
	}
	else
	{
		return 100;
	}
}

void Mob::CommonBreakSneakHide(bool bug_sneak, bool skip_sneak)
{
	bool was_hidden = hidden || improved_hidden;
	bool was_sneaking = sneaking;

	if (!was_hidden && !was_sneaking)
		return;

	if(was_hidden)
	{
		hidden = false;
		improved_hidden = false;
		invisible = false;
		//SetInvisible(INVIS_OFF);
		SetInvisible(false);
	}

	if (was_sneaking && !skip_sneak)
	{
		sneaking = false;
		// AK sometimes updated sneak server side, without sending the client a packet causing a desync. It never happened while hidden.
		if (bug_sneak && !was_hidden)
		{
			SendAppearancePacket(AT_Sneak, 0, true, true);
			Log(Logs::General, Logs::Skills, "Common break setting sneak to 0. Skipping self update...");
			return;
		}
		else
		{
			SendAppearancePacket(AT_Sneak, 0);
		}
	}

	if (IsClient() && (!skip_sneak || (was_hidden && !was_sneaking)))
	{
		auto app = new EQApplicationPacket(OP_CancelSneakHide, 0);
		CastToClient()->FastQueuePacket(&app);
		Log(Logs::General, Logs::Skills, "Sent CancelSneakHide packet.");
		return;
	}
}

int Mob::RollD202(double offense, double mitigation)
{
	int atkRoll = zone->random.Roll0(offense + 5);
	int defRoll = zone->random.Roll0(mitigation + 5);

	int avg = (offense + mitigation + 10) / 2;
	int index = std::max(0, (atkRoll - defRoll) + (avg / 2));
	index = (index * 20) / avg;
	index = std::max(0, index);
	index = std::min(19, index);

	return index + 1;
}

bool NPC::Attack2(Mob* other, int hand, int damagePct)
{   
	if (!other) {
		SetTarget(nullptr);
		Log(Logs::General, Logs::Error, "A null Mob object was passed to NPC::Attack() for evaluation!");
		return false;
	}

	if (hand != EQ::invslot::slotSecondary)
		hand = EQ::invslot::slotPrimary;

	if (other->HasDied())
		return false;
	
	if(!CombatRange(other))
		return false;
	
	

	/*
	if(IsPet() && GetOwner()->IsClient() && other->IsMezzed()) {
		RemoveFromHateList(other);
		GetOwner()->Message_StringID(CC_Yellow, CANNOT_WAKE, GetCleanName(), other->GetCleanName());
		return false;
	}
	*/
	
	int damage = 1;

	if(!GetTarget())
		SetTarget(other);

	//Check that we can attack before we calc heading and face our target
	if (!IsAttackAllowed(other)) {
		if (this->GetOwnerID())
			this->SayString(NOT_LEGAL_TARGET);
		if(other) {
			RemoveFromHateList(other);
			Log(Logs::Detail, Logs::Combat, "I am not allowed to attack %s", other->GetName());
		}
		return false;
	}
	if (!IsFeared() && !IsRooted())
		FaceTarget(GetTarget());

	EQ::skills::SkillType skillinuse = EQ::skills::SkillHandtoHand;
	if (hand == EQ::invslot::slotSecondary)
		skillinuse = static_cast<EQ::skills::SkillType>(GetSecSkill());
	else
		skillinuse = static_cast<EQ::skills::SkillType>(GetPrimSkill());

	//figure out what weapon they are using, if any
	const EQ::ItemData* weapon = nullptr;
	if (equipment[hand] > 0)
		weapon = database.GetItem(equipment[hand]);

	//We don't factor much from the weapon into the attack.
	//Just the skill type so it doesn't look silly using punching animations and stuff while wielding weapons
	if(weapon) {
		Log(Logs::Detail, Logs::Combat, "Attacking with weapon: %s (%d) (too bad im not using it for much)", weapon->Name, weapon->ID);

		if(hand == EQ::invslot::slotSecondary && weapon->ItemType == EQ::item::ItemTypeShield){
			Log(Logs::Detail, Logs::Combat, "Attack with shield canceled.");
			return false;
		}

		switch(weapon->ItemType){
			case EQ::item::ItemType1HSlash:
				skillinuse = EQ::skills::Skill1HSlashing;
				break;
			case EQ::item::ItemType2HSlash:
				skillinuse = EQ::skills::Skill2HSlashing;
				break;
			case EQ::item::ItemType1HPiercing:
				//skillinuse = EQ::skills::Skill1HPiercing;
				//break;
			case EQ::item::ItemType2HPiercing:
				skillinuse = EQ::skills::Skill1HPiercing; // change to Skill2HPiercing once activated
				break;
			case EQ::item::ItemType1HBlunt:
				skillinuse = EQ::skills::Skill1HBlunt;
				break;
			case EQ::item::ItemType2HBlunt:
				skillinuse = EQ::skills::Skill2HBlunt;
				break;
			case EQ::item::ItemTypeBow:
				skillinuse = EQ::skills::SkillArchery;
				break;
			case EQ::item::ItemTypeLargeThrowing:
			case EQ::item::ItemTypeSmallThrowing:
				skillinuse = EQ::skills::SkillThrowing;
				break;
			default:
				skillinuse = EQ::skills::SkillHandtoHand;
				break;
		}
	}

	//int baseDamage = GetBaseDamage(other, hand);
	//int baseDamage = EQ::skills::GetBaseDamage(skillinuse);
	int baseDamage = GetBaseDamage();
	int damageBonus = GetDamageBonus();
	int hate = baseDamage / 2;
	
	//do attack animation regardless of whether or not we can hit below
	int8 charges = 0;
	EQ::ItemInstance weapon_inst(weapon, charges);
	//AttackAnimation(skillinuse, hand, &weapon_inst);
	AttackAnimation(hand, &weapon_inst, skillinuse);

	// Remove this once Skill2HPiercing is activated
	//Work-around for there being no 2HP skill - We use 99 for the 2HB animation and 36 for pierce messages
	if(skillinuse == 99)
		skillinuse = static_cast<EQ::skills::SkillType>(36);

	if (other->IsImmuneToMelee(this, hand))
	{
		if (other->IsClient())
		{
			other->AvoidDamage2(this, damage);				// Even if we are immune, we still want to check for ripsote, dodge, parry, and block skillups.
			other->AvoidanceCheck(this, skillinuse);		// this is just for the Defense skill raise check.  Only misses should raise the skill
															// I'm assuming Sony still did avoidance checks on invuln swings, else DA might raise
		}													// the Defense skill too much

		damage = DMG_INVULNERABLE;
	}
	else
	{
		// check avoidance skills
		other->AvoidDamage2(this, damage);

		if (damage > 0)
		{
			// check avoidance AC
			if (!other->AvoidanceCheck(this, skillinuse))
			{
				damage = DMG_MISS;
			}
		}
	}

	if (damage > 0)
	{
		damage = damageBonus + CalcMeleeDamage(other, baseDamage, skillinuse);

		if (damagePct <= 0)
			damagePct = 100;
		damage = damage * damagePct / 100;
		
		damage += damage * other->GetSpellBonuses().MeleeMitigationEffect / 100;

		if (other->IsClient() && IsPet() && GetUltimateOwner()->IsClient())
			damage = damage * RuleI(World, PVPPetDamageMitigation) / 100;

		//other->TryShielderDamage(this, damage, skillinuse);	// warrior /shield

		Log(Logs::Detail, Logs::Combat, "Final damage against %s: %d", other->GetName(), damage);
	}

	Log(Logs::Detail, Logs::Combat, "Generating hate %d towards %s", hate, GetName());

	other->AddToHateList(this, hate);

	if(GetHP() > 0 && !other->HasDied())
	{
		other->Damage(this, damage, SPELL_UNKNOWN, skillinuse, false); // Not avoidable client already had thier chance to Avoid
	} else
		return false;

	if (HasDied()) //killed by damage shield ect
		return false;

	MeleeLifeTap(damage);

	CommonBreakInvisible();

	//I doubt this works...
	if (!GetTarget())
		return true; //We killed them
	
/*
	if(!other->HasDied())
	{
		if (damage > 0)			// NPCs only proc innate procs on a hit
			;//TryInnateProc(other); FIX THIS
	}

*/
	if (!other->HasDied()) {
		TryWeaponProc(nullptr, weapon, other, hand);	//no weapon

		if (!other->HasDied())
			TrySpellProc(nullptr, weapon, other, hand);

		if (damage > 0 && HasSkillProcSuccess() && !other->HasDied())
			TrySkillProc(other, skillinuse, 0, true, hand);
	}

	// now check ripostes
	if (damage == DMG_RIPOSTED) { // riposting
		DoRiposte(other);
	}

	if (damage > 0)
		return true;
	else
		return false;
}

// Our database uses a min hit and max hit system, instead of Sony's DB + baseDmg * 0.1-2.0
// This calcs a DB (which is minHit - DI) from min and max hits
int NPC::GetDamageBonus()
{
	if (min_dmg > max_dmg)
		return min_dmg;

	int di1k = ((max_dmg - min_dmg) * 1000) / 19;		// multiply damage interval by 1000 to avoid using floats
	di1k = (di1k + 50) / 100 * 100;						// round DI to nearest tenth of a point
	int db = max_dmg * 1000 - di1k * 20;

	return db / 1000;
}
