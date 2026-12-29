#include "CGameplayTags.h"

namespace CTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Attack, "Input.Attack", "기본 공격 입력");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Dodge, "Input.Dodge", "회피 입력");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Dead, "State.Dead", "사망");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Invincible, "State.Invincible", "무적");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_CanCombo, "State.CanCombo", "콤보 선입력 구간");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_CanCancel, "State.CanCancel", "후딜 캔슬 구간");	
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Targeting, "State.Targeting", "스킬 조준 중");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Weapon_Bare, "State.Weapon.Bare", "보스 맨손");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Weapon_Hammer, "State.Weapon.Hammer", "보스 망치");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Weapon_DualHammer, "State.Weapon.DualHammer", "보스 쌍망치");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Groggy, "State.Groggy", "보스 그로기 중");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Guard, "State.Guard", "가드로 막히는 구간");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Hit, "Event.Hit", "피격이벤트");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Hit_Flinch, "Event.Hit.Flinch", "경직 피격");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Hit_Down, "Event.Hit.Down", "다운 피격");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Combo_Check, "Event.Combo.Check", "콤보 판정 지점");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Attack_Hit, "Event.Attack.Hit", "공격 판정");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Skill_Hit, "Event.Skill.Hit", "스킬 범위 판정 시점");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Skill_HitBegin, "Event.Skill.HitBegin", "스킬 판정 구간 시작");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Skill_HitEnd, "Event.Skill.HitEnd", "스킬 판정 구간 끝");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Target_Confirm, "Event.Target.Confirm", "조준 확정");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Pattern_Hit, "Event.Pattern.Hit", "보스 패턴 타격 시점");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Pattern_HitBegin, "Event.Pattern.HitBegin", "보스 장판 시작");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Boss_NextPhase, "Event.Boss.NextPhase", "보스 다음 페이즈 시작");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Lock_Move, "Lock.Move", "이동 차단");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Lock_Rotate, "Lock.Rotate", "회전 차단");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Attack, "Ability.Attack", "기본 공격 Ability");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Dodge, "Ability.Dodge", "회피 Ability");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Down, "Ability.Down", "다운 Ability");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Skill, "Ability.Skill", "스킬 공통 부모");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Boss_Pattern, "Ability.Boss.Pattern", "보스 패턴");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Boss_Groggy, "Ability.Boss.Groggy", "보스 그로기");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Trait_Counter, "Ability.Trait.Counter", "카운터");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Guard, "Ability.Guard", "가드 Ability");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Damage, "Data.Damage", "데미지 수치");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_HitReact_Flinch, "Data.HitReact.Flinch", "경직 데미지");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_HitReact_Down, "Data.HitReact.Down", "다운 데미지");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Cooldown, "Data.Cooldown", "쿨타임 시간");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Knockback, "Data.Knockback", "밀어내기 거리");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_KnockbackDuration, "Data.KnockbackDuration", "밀어내기 시간");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_GroggyDamage, "Data.GroggyDamage", "무력화 수치");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Response_Counter, "Data.Response.Counter", "카운터로 대응");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Response_Guard, "Data.Response.Guard", "가드로 대응");
}