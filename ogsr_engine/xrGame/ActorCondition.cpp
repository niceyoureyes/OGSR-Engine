#include "stdafx.h"
#include "actorcondition.h"
#include "actor.h"
#include "actorEffector.h"
#include "inventory.h"
#include "level.h"
#include "sleepeffector.h"
#include "game_base_space.h"
#include "xrserver.h"
#include "ai_space.h"
#include "script_callback_ex.h"
#include "script_game_object.h"
#include "game_object_space.h"
#include "script_callback_ex.h"
#include "object_broker.h"
#include "weapon.h"
#include "PDA.h"
#include "ai/monsters/BaseMonster/base_monster.h"
#include "UI.h"
#include "HUDManager.h"

BOOL GodMode() { return psActorFlags.test(AF_GODMODE); }

CActorCondition::CActorCondition(CActor* object) : inherited(object)
{    
    m_conds_active[eCondTypeHealth] = 1;
    m_conds_active[eCondTypePower] = 1;
    m_conds_active[eCondTypeBleeding] = 1;
    m_conds_active[eCondTypeRadiation] = 1;
    m_conds_active[eCondTypePsyHealth] = 1;
    m_conds_active[eCondTypeAlcohol] = 1;
    m_conds_active[eCondTypeSatiety] = 1;
    m_conds_active[eCondTypeThirst] = 1;
    m_conds_active[eCondTypeMorale] = 1;

    m_fJumpPower = 0.f;
    m_fWalkPower = 0.f;
    m_fStandPower = 0.f;
    m_fJumpWeightPower = 0.f;
    m_fWalkWeightPower = 0.f;
    m_fOverweightJumpK = 0.f;
    m_fOverweightWalkK = 0.f;
    m_fAccelK = 0.f;
    m_fSprintK = 0.f;

    m_bJumpRequirePower = false;

    VERIFY(object);
    m_object = object;
    m_condition_flags.zero();

    m_f_time_affected = Device.fTimeGlobal;

    monsters_feel_touch = xr_new<Feel::Touch>();
    monsters_aura_radius = 0.f;
}

CActorCondition::~CActorCondition(void) { xr_delete(monsters_feel_touch); }

void CActorCondition::LoadCondition(LPCSTR entity_section)
{
    inherited::LoadCondition(entity_section);

    LPCSTR section = READ_IF_EXISTS(pSettings, r_string, entity_section, "condition_sect", entity_section);

    m_fJumpPower = pSettings->r_float(section, "jump_power");
    m_fWalkPower = pSettings->r_float(section, "walk_power");
    m_fStandPower = pSettings->r_float(section, "stand_power");
    m_fJumpWeightPower = pSettings->r_float(section, "jump_weight_power");
    m_fWalkWeightPower = pSettings->r_float(section, "walk_weight_power");
    m_fOverweightJumpK = pSettings->r_float(section, "overweight_jump_k");
    m_fOverweightWalkK = pSettings->r_float(section, "overweight_walk_k");
    m_fAccelK = pSettings->r_float(section, "accel_k");
    m_fSprintK = pSettings->r_float(section, "sprint_k");

    m_bJumpRequirePower = READ_IF_EXISTS(pSettings, r_bool, section, "jump_require_power", false);

    // порог силы и здоровья меньше которого актер начинает хромать
    m_fLimpingHealthBegin = pSettings->r_float(section, "limping_health_begin");
    m_fLimpingHealthEnd = pSettings->r_float(section, "limping_health_end");
    R_ASSERT(m_fLimpingHealthBegin <= m_fLimpingHealthEnd);

    m_fLimpingPowerBegin = pSettings->r_float(section, "limping_power_begin");
    m_fLimpingPowerEnd = pSettings->r_float(section, "limping_power_end");
    R_ASSERT(m_fLimpingPowerBegin <= m_fLimpingPowerEnd);

    m_fCantWalkPowerBegin = pSettings->r_float(section, "cant_walk_power_begin");
    m_fCantWalkPowerEnd = pSettings->r_float(section, "cant_walk_power_end");
    R_ASSERT(m_fCantWalkPowerBegin <= m_fCantWalkPowerEnd);

    m_fCantSprintPowerBegin = pSettings->r_float(section, "cant_sprint_power_begin");
    m_fCantSprintPowerEnd = pSettings->r_float(section, "cant_sprint_power_end");
    R_ASSERT(m_fCantSprintPowerBegin <= m_fCantSprintPowerEnd);

    m_fPowerLeakSpeed = pSettings->r_float(section, "max_power_leak_speed");
    m_MaxWalkWeight = pSettings->r_float(section, "max_walk_weight");

    SetSpeedAlcohol(pSettings->r_float(section, "alcohol_v"));
    SetSpeedPower(READ_IF_EXISTS(pSettings, r_float, section, "power_v", 0.0f));
    m_JumpDeltaCoef = READ_IF_EXISTS(pSettings, r_float, section, "jump_delta_coef", 0.0f);

    SetSpeedSatiety(pSettings->r_float(section, "satiety_v"));
    SetRel_SatietyPower(pSettings->r_float(section, "satiety_power_v"));
    SetRel_SatietyHealth(pSettings->r_float(section, "satiety_health_v"));
    
    SetSpeedThirst(pSettings->r_float(section, "thirst_v"));
    SetRel_ThirstPower(pSettings->r_float(section, "thirst_power_v"));
    SetRel_ThirstHealth(pSettings->r_float(section, "thirst_health_v"));
}

void CActorCondition::UpdateCondition()
{
    if (GodMode())
        return;
    if (!object().g_Alive())
        return;
    if (!object().Local() && m_object != Level().CurrentViewEntity())
        return;

    if (m_fPowerLeakSpeed > 0.0f)
    {
        float k_max_power = 1.0f;

        SetMaxPower(GetMaxPower() - m_fPowerLeakSpeed * m_fDeltaTime * k_max_power);
    }

    CEffectorCam* ce = Actor()->Cameras().GetCamEffector((ECamEffectorType)effAlcohol);
    if ((GetAlcohol() > 0.0001f))
    {
        if (!ce)
        {
            AddEffector(m_object, effAlcohol, "effector_alcohol", fastdelegate::MakeDelegate(this, &CActorCondition::GetAlcohol));
        }
    }
    else
    {
        if (ce)
            RemoveEffector(m_object, effAlcohol);
    }

    CEffectorPP* ppe = object().Cameras().GetPPEffector((EEffectorPPType)effPsyHealth);

    string64 pp_sect_name;
    shared_str ln = Level().name();
    strconcat(sizeof(pp_sect_name), pp_sect_name, "effector_psy_health", "_", *ln);
    if (!pSettings->section_exist(pp_sect_name))
        strcpy_s(pp_sect_name, "effector_psy_health");

    if (!fsimilar(GetPsyHealth(), 1.0f, 0.05f))
    {
        if (!ppe)
        {
            AddEffector(m_object, effPsyHealth, pp_sect_name, fastdelegate::MakeDelegate(this, &CActorCondition::GetPsy));
        }
    }
    else
    {
        if (ppe)
            RemoveEffector(m_object, effPsyHealth);
    }

    if (fis_zero(GetPsyHealth()))
        SetHealth(0.0f);

    inherited::UpdateCondition();

    UpdateTutorialThresholds();

    AffectDamage_InjuriousMaterialAndMonstersInfluence();
}

void CActorCondition::AffectDamage_InjuriousMaterialAndMonstersInfluence()
{
    float one = 0.1f;
    float tg = Device.fTimeGlobal;
    if (m_f_time_affected + one > tg)
    {
        return;
    }

    clamp(m_f_time_affected, tg - (one * 3), tg);

    float psy_influence = 0;
    float fire_influence = 0;
    float radiation_influence = GetInjuriousMaterialDamage(); // Get Radiation from Material

    // Add Radiation and Psy Level from Monsters
    monsters_feel_touch->feel_touch_update(object().Position(), monsters_aura_radius, {}, [&](const auto O) -> bool {
        const auto monster = smart_cast<CBaseMonster*>(O);
        return monster ? true : false;
    });
    for (const auto& it : monsters_feel_touch->feel_touch)
    {
        const auto monster = smart_cast<CBaseMonster*>(it);
        if (!monster)
            continue;
        psy_influence += monster->get_psy_influence();
        radiation_influence += monster->get_radiation_influence();
        fire_influence += monster->get_fire_influence();
    }
    /*
        CPda* const pda						=	m_object->GetPDA();

        if ( pda )
        {
            using monsters = xr_vector<CObject*>;

            for ( monsters::const_iterator	it	=	pda->feel_touch.begin();
                                            it	!=	pda->feel_touch.end();
                                            ++it )
            {
                CBaseMonster* const	monster		=	smart_cast<CBaseMonster*>(*it);
                if ( !monster || !monster->g_Alive() ) continue;

                psy_influence					+=	monster->get_psy_influence();
                radiation_influence				+=	monster->get_radiation_influence();
                fire_influence					+=	monster->get_fire_influence();
            }
        }
    */

    struct
    {
        ALife::EHitType type;
        float value;

    } hits[] = {{ALife::eHitTypeRadiation, radiation_influence * one}, {ALife::eHitTypeTelepatic, psy_influence * one}, {ALife::eHitTypeBurn, fire_influence * one}};

    NET_Packet np;

    while (m_f_time_affected + one < tg)
    {
        m_f_time_affected += one;

        for (auto& hit : hits)
        {
            float damage = hit.value;
            ALife::EHitType type = hit.type;

            if (damage > EPS)
            {
                SHit HDS = SHit(damage,
                                //.								0.0f,
                                Fvector().set(0, 1, 0), nullptr, BI_NONE, Fvector().set(0, 0, 0), 0.0f, type, 0.0f, false);

                HDS.GenHeader(GE_HIT, m_object->ID());
                HDS.Write_Packet(np);
                CGameObject::u_EventSend(np);
            }

        } // for

    } // while
}

#include "characterphysicssupport.h"
float CActorCondition::GetInjuriousMaterialDamage()
{
    /*
        u16 mat_injurios = m_object->character_physics_support()->movement()->injurious_material_idx();

        if(mat_injurios!=GAMEMTL_NONE_IDX)
        {
            const SGameMtl* mtl		= GMLib.GetMaterialByIdx(mat_injurios);
            return					mtl->fInjuriousSpeed;
        }else
    */
    return 0.0f;
}

CWound* CActorCondition::ConditionHit(SHit* pHDS)
{
    if (GodMode())
        return NULL;
    return inherited::ConditionHit(pHDS);
}

void CActorCondition::PowerHit(float power_, bool apply_outfit)
{
    SetPower(GetPower() - (apply_outfit ? HitPowerEffect(power_) : power_));
}



void CActorCondition::UpdatePower(bool is_jump)
{
    static bool need_set_weight_scaler = 1;
    EActorMoveType movet;
    ECondType ect;
    float x, xk = 1.f;
    float y, yk = 1.f;
    float overweight;

    if (is_jump)
    {
        ect = eCondTypeWeightJump;
        movet = eActMoveTypeJump;
    }
    else if (!(object().mstate_real & mcAnyMove))
    {
        ect = eCondTypeWeightStand;
        movet = eActMoveTypeStand;
    }
    else if (isActorAccelerated(object().mstate_real, object().IsZoomAimingMode()))
    {
        if ((object().mstate_real & mcSprint))
        {
            ect = eCondTypeWeightRun;
            movet = eActMoveTypeRun;
        }
        else
        {
            ect = eCondTypeWeightAccel;
            movet = eActMoveTypeAccel;
        }
    }
    else
    {
        ect = eCondTypeWeightWalk;
        movet = eActMoveTypeWalk;
    }
    
    /* First time initialisation */
    if (need_set_weight_scaler)
    {
        need_set_weight_scaler = 0;
        overweight = 0 - object().inventory().GetMaxWeight();
        m_scaler.Load(eCondTypeWeightStand, eCondTypePower, overweight, 20, {overweight, 0, 10, 20}, {0, 0, 0, 0 });
        m_scaler.Load(eCondTypeWeightWalk , eCondTypePower, overweight, 20, {overweight, 0, 10, 20}, {0, 1, 3, 7 });
        m_scaler.Load(eCondTypeWeightAccel, eCondTypePower, overweight, 20, {overweight, 0, 10, 20}, {1, 2, 4, 8 });
        m_scaler.Load(eCondTypeWeightRun  , eCondTypePower, overweight, 20, {overweight, 0, 10, 20}, {2, 3, 5, 9 });
        m_scaler.Load(eCondTypeWeightJump , eCondTypePower, overweight, 20, {overweight, 0, 10, 20}, {3, 5, 8, 13});

        m_move_coefs[eActMoveTypeStand] = CActorMoveCoef(2.0, 0.025, 1);
        m_move_coefs[eActMoveTypeWalk]  = CActorMoveCoef(1.4, 0.025, 1);
        m_move_coefs[eActMoveTypeAccel] = CActorMoveCoef(1.2, 0.025, 2);
        m_move_coefs[eActMoveTypeRun]   = CActorMoveCoef(1.0, 0.025, 4);
        m_move_coefs[eActMoveTypeJump]  = CActorMoveCoef(0.5, 0.025, 8);
    }

    /* Calc common koef */
    float power_k = 1;
    float rad_roat_k = m_scaler.Scale(eCondTypeRadiation, eCondTypePower, GetRadiation());
    float bleeding_k = 0;
    float starve_k = (m_bIsBleeding) ? 0 : m_scaler.Scale(eCondTypeSatiety, eCondTypePower, GetSatiety());
    float dry_k = (m_bIsBleeding) ? 0 : m_scaler.Scale(eCondTypeThirst, eCondTypePower, GetThirst());
    float artifact_k = GetSpeedArtPower();
    x = power_k + rad_roat_k + bleeding_k + starve_k + dry_k + artifact_k;
    overweight = object().GetCarryWeight() - object().MaxCarryWeight();

    /* Justify koef */
    x = m_move_coefs[movet].CalcMoveCoef(x);
    y = m_scaler.Scale(ect, eCondTypePower, overweight);

    if (is_jump)
    {
        ChangePower((x * xk - y * yk) * GetSpeedPower() * m_JumpDeltaCoef);
    }
    else
    {
        ChangeSpeedTotalValue(eCondTypePower, (x * xk - y * yk) * GetSpeedPower());
    }
}



// weight - "удельный" вес от 0..1
void CActorCondition::ConditionJump(float weight)
{
    (void)weight;
    UpdatePower(1);
}

bool CActorCondition::IsCantWalk()
{
    if (GetPower() < m_fCantWalkPowerBegin)
        m_condition_flags.set(eCantWalk, TRUE);
    else if (GetPower() > m_fCantWalkPowerEnd)
        m_condition_flags.set(eCantWalk, FALSE);
    return m_condition_flags.test(eCantWalk);
}



#include "CustomOutfit.h"

bool CActorCondition::IsCantWalkWeight()
{
    if (!GodMode())
    {
        float max_w = m_MaxWalkWeight + object().ArtefactsAddWeight();

        CCustomOutfit* outfit = m_object->GetOutfit();
        if (outfit)
            max_w += outfit->m_additional_weight;

        if (object().GetCarryWeight() > max_w)
            return true;
    }
    return false;
}

bool CActorCondition::IsCantSprint()
{
    if (GetPower() < m_fCantSprintPowerBegin)
        m_condition_flags.set(eCantSprint, TRUE);
    else if (GetPower() > m_fCantSprintPowerEnd)
        m_condition_flags.set(eCantSprint, FALSE);
    return m_condition_flags.test(eCantSprint);
}

bool CActorCondition::IsCantJump(float weight)
{
    if (!m_bJumpRequirePower || GodMode())
    {
        return false;
    }

    float power_ = m_fJumpPower;
    power_ += m_fJumpWeightPower * weight * (weight > 1.f ? m_fOverweightJumpK : 1.f);
    return GetPower() < HitPowerEffect(power_);
}

bool CActorCondition::IsLimping()
{
    if (GetPower() < m_fLimpingPowerBegin || GetHealth() < m_fLimpingHealthBegin)
        m_condition_flags.set(eLimping, TRUE);
    else if (GetPower() > m_fLimpingPowerEnd && GetHealth() > m_fLimpingHealthEnd)
        m_condition_flags.set(eLimping, FALSE);
    return m_condition_flags.test(eLimping);
}
extern bool g_bShowHudInfo;

void CActorCondition::save(NET_Packet& output_packet)
{
    inherited::save(output_packet);
    save_data(m_conds[eCondTypeAlcohol].cur, output_packet);
    save_data(m_condition_flags, output_packet);
    save_data(m_conds[eCondTypeSatiety].cur, output_packet);
    save_data(m_conds[eCondTypeThirst].cur, output_packet);
}

#include "alife_registry_wrappers.h"
#include "alife_simulator_header.h"

void CActorCondition::load(IReader& input_packet)
{
    inherited::load(input_packet);
    load_data(m_conds[eCondTypeAlcohol].cur, input_packet);
    load_data(m_condition_flags, input_packet);
    load_data(m_conds[eCondTypeSatiety].cur, input_packet);
    load_data(m_conds[eCondTypeThirst].cur, input_packet);
}

void CActorCondition::reinit()
{
    inherited::reinit();
    m_condition_flags.set(eLimping, FALSE);
    m_condition_flags.set(eCantWalk, FALSE);
    m_condition_flags.set(eCantSprint, FALSE);
}

void CActorCondition::UpdateTutorialThresholds()
{
    string256 cb_name;
    static float _cPowerThr = pSettings->r_float("tutorial_conditions_thresholds", "power");
    static float _cPowerMaxThr = pSettings->r_float("tutorial_conditions_thresholds", "max_power");
    static float _cBleeding = pSettings->r_float("tutorial_conditions_thresholds", "bleeding");
    static float _cSatiety = pSettings->r_float("tutorial_conditions_thresholds", "satiety");
    static float _cRadiation = pSettings->r_float("tutorial_conditions_thresholds", "radiation");
    static float _cWpnCondition = pSettings->r_float("tutorial_conditions_thresholds", "weapon_jammed");
    static float _cPsyHealthThr = pSettings->r_float("tutorial_conditions_thresholds", "psy_health");
    static float _cThirst = 0.0f;

    if (Core.Features.test(xrCore::Feature::actor_thirst))
    {
        _cThirst = pSettings->r_float("tutorial_conditions_thresholds", "thirst");
    }

    bool b = true;
    if (b && !m_condition_flags.test(eCriticalPowerReached) && GetPower() < _cPowerThr)
    {
        m_condition_flags.set(eCriticalPowerReached, TRUE);
        b = false;
        strcpy_s(cb_name, "_G.on_actor_critical_power");
    }

    if (b && !m_condition_flags.test(eCriticalMaxPowerReached) && GetMaxPower() < _cPowerMaxThr)
    {
        m_condition_flags.set(eCriticalMaxPowerReached, TRUE);
        b = false;
        strcpy_s(cb_name, "_G.on_actor_critical_max_power");
    }

    if (b && !m_condition_flags.test(eCriticalBleedingSpeed) && BleedingSpeed() > _cBleeding)
    {
        m_condition_flags.set(eCriticalBleedingSpeed, TRUE);
        b = false;
        strcpy_s(cb_name, "_G.on_actor_bleeding");
    }

    if (b && !m_condition_flags.test(eCriticalSatietyReached) && GetSatiety() < _cSatiety)
    {
        m_condition_flags.set(eCriticalSatietyReached, TRUE);
        b = false;
        strcpy_s(cb_name, "_G.on_actor_satiety");
    }

    if (Core.Features.test(xrCore::Feature::actor_thirst))
    {
        if (b && !m_condition_flags.test(eCriticalThirstReached) && GetThirst() < _cThirst)
        {
            m_condition_flags.set(eCriticalThirstReached, true);
            b = false;
            xr_strcpy(cb_name, "_G.on_actor_thirst");
        }
    }

    if (b && !m_condition_flags.test(eCriticalRadiationReached) && GetRadiation() > _cRadiation)
    {
        m_condition_flags.set(eCriticalRadiationReached, TRUE);
        b = false;
        strcpy_s(cb_name, "_G.on_actor_radiation");
    }

    if (b && !m_condition_flags.test(ePhyHealthMinReached) && GetPsyHealth() < _cPsyHealthThr)
    {
        m_condition_flags.set(ePhyHealthMinReached, TRUE);
        b = false;
        strcpy_s(cb_name, "_G.on_actor_psy");
    }

    if (b && !m_condition_flags.test(eCantWalkWeight) && IsCantWalkWeight())
    {
        m_condition_flags.set(eCantWalkWeight, TRUE);
        b = false;
        strcpy_s(cb_name, "_G.on_actor_cant_walk_weight");
    }

    if (b && !m_condition_flags.test(eWeaponJammedReached) && m_object->inventory().GetActiveSlot() != NO_ACTIVE_SLOT)
    {
        PIItem item = m_object->inventory().ItemFromSlot(m_object->inventory().GetActiveSlot());
        CWeapon* pWeapon = smart_cast<CWeapon*>(item);
        if (pWeapon && pWeapon->GetCondition() < _cWpnCondition)
        {
            m_condition_flags.set(eWeaponJammedReached, TRUE);
            b = false;
            strcpy_s(cb_name, "_G.on_actor_weapon_jammed");
        }
    }

    if (!b)
    {
        luabind::functor<LPCSTR> fl;
        R_ASSERT(ai().script_engine().functor<LPCSTR>(cb_name, fl));
        fl();
    }
}

bool CActorCondition::DisableSprint(SHit* pHDS)
{
    return (pHDS->hit_type != ALife::eHitTypeTelepatic) && (pHDS->hit_type != ALife::eHitTypeChemicalBurn) && (pHDS->hit_type != ALife::eHitTypeBurn) &&
        (pHDS->hit_type != ALife::eHitTypeRadiation);
}

float CActorCondition::HitSlowmo(SHit* pHDS)
{
    float ret;
    if (pHDS->hit_type == ALife::eHitTypeWound || pHDS->hit_type == ALife::eHitTypeStrike)
    {
        ret = pHDS->damage();
        clamp(ret, 0.0f, 1.f);
    }
    else
        ret = 0.0f;

    return ret;
}

void CActorCondition::net_Relcase(CObject* O)
{
    if (Level().is_removing_objects())
        return;
    monsters_feel_touch->feel_touch_relcase(O);
}
