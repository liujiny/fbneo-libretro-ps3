// Included after RL, MOVLL, IRQ handling and the PPC dispatcher are declared.
// Handles board-declared idle/device loads and on-chip peripheral register accesses.
#ifndef FBNEO_SH3_DRC_MOVLL_SERVICE_H
#define FBNEO_SH3_DRC_MOVLL_SERVICE_H
#if defined(_XBOX)
#include "salvia_cv1k_probe.h"
#endif
#ifndef SALVIA_CV1K_PROBE
#define SALVIA_CV1K_PROBE 0
#endif
template<bool Count> static bool sh3_drc_service_movll(unsigned opcode)
{
 if(!sh3_drc_enabled) {
  if(Count) ++sh3_drc_work.movll_service_rejects;
  return false;
 }
 const unsigned hi = opcode & 0xf000u;
 const unsigned lo = opcode & 15u;
 const bool is_read  = ((hi == 0x6000u) && ((lo <= 2u) || (lo >= 4u && lo <= 6u))) ||
                       (hi == 0x5000u) ||
                       ((hi == 0x0000u) && (lo >= 12u && lo <= 14u));
 const bool is_write = ((hi == 0x2000u) && ((lo <= 2u) || (lo >= 4u && lo <= 6u))) ||
                       (hi == 0x1000u) ||
                       ((hi == 0x0000u) && (lo >= 4u && lo <= 6u));
 if(!is_read && !is_write) {
  if(Count) ++sh3_drc_work.movll_service_rejects;
  return false;
 }
 const unsigned size = (hi == 0x1000u || hi == 0x5000u) ? 4u : (1u << (lo & 3u));
 unsigned address = 0;
 if(hi == 0x1000u) {
  const unsigned rn = (opcode >> 8u) & 15u;
  address = m_r[rn] + (lo * 4u);
 } else if(hi == 0x5000u) {
  const unsigned rm = (opcode >> 4u) & 15u;
  address = m_r[rm] + (lo * 4u);
 } else if(hi == 0x0000u) {
  if(is_write) {
   const unsigned rn = (opcode >> 8u) & 15u;
   address = m_r[0] + m_r[rn];
  } else {
   const unsigned rm = (opcode >> 4u) & 15u;
   address = m_r[0] + m_r[rm];
  }
 } else if(is_read) {
  address = m_r[(opcode >> 4u) & 15u];
 } else {
  const unsigned rn = (opcode >> 8u) & 15u;
  address = (lo >= 4u) ? (m_r[rn] - size) : m_r[rn];
 }
 if(address & (size - 1u)) {
  if(Count) ++sh3_drc_work.movll_service_rejects;
  return false;
 }
 const unsigned physical = address & AM;
 unsigned idle_ram = 0, idle_pc = 0, device = 2;
 const unsigned handler_pc = (m_delay ? m_pc : m_pc + 2u) & AM;
 bool eligible = false;
 if((opcode & 0xf00fu) == 0x6002u && address < 0xe0000000u) {
  if(physical == sh3_ppc_state.mirror_watch && sh3_idle_watch_ram && sh3_idle_watch_pc) {
   // Live idle metadata, including the PC observed AFTER delay-slot prologue.
   idle_ram = *sh3_idle_watch_ram; idle_pc = *sh3_idle_watch_pc;
   eligible = (physical == idle_ram) &&
    ((physical & ~(unsigned)SH3_PAGEM) == sh3_ppc_state.mirror_page) &&
    ((uintptr_t)sh3_ppc_state.read_mirror >= SH3_MAXHANDLER) &&
    ((uintptr_t)MemMapR[physical >> SH3_SHIFT] == sh3_ppc_state.mirror_handler);
  } else {
   for(unsigned i = 0; i < 2; ++i) {
    const Sh3DrcDeviceRead &read = sh3_device_reads[i];
    if(read.callback && physical == read.address &&
       (uintptr_t)MemMapR[physical >> SH3_SHIFT] == read.handler &&
       ReadLong[read.handler] == read.callback) {
     device = i; eligible = true; break;
    }
   }
  }
 }
 if(!eligible && ((physical >= SH3_LOWER_REGBASE && physical <= SH3_LOWER_REGEND) ||
                  (address >= SH3_UPPER_REGBASE && address <= SH3_UPPER_REGEND) ||
                  (physical >= 0x10000000u && physical <= 0x180000ffu))) {
  eligible = true;
 }
 if(!eligible) {
  if(Count) ++sh3_drc_work.movll_service_rejects;
  return false;
 }
 int before = 0;
#if SALVIA_CV1K_PROBE
 static unsigned probeTick = 0;
 const bool probeNow = ((++probeTick & 63u) == 0);
 unsigned long long probeStart = 0;
 if(probeNow) probeStart = salvia_cv1k_tick();
#endif
 if(Count) {
  before = m_sh4_icount; ++sh3_drc_work.movll_services;
  if(device < 2) ++sh3_drc_work.device_services[device];
  else if(idle_ram) sh3_drc_work.idle_candidates.observe(m_delay ? m_delay : m_pc, handler_pc,
   opcode, address, idle_ram, idle_pc, true, m_delay != 0, SH3_FB_UNKNOWN);
 }
 // Exactly the original interpreter instruction prologue. In a delay slot
 // the branch target and PR are already committed by the compiled branch.
 if(m_delay) m_delay = 0; else m_pc += 2;
 m_ppc = m_pc;
 switch(hi) {
  case 0x1000u: MOVLS4((UINT16)opcode); break;
  case 0x5000u: MOVLL4((UINT16)opcode); break;
  case 0x0000u:
   switch(lo) {
    case 0x04: MOVBS0((UINT16)opcode); break;
    case 0x05: MOVWS0((UINT16)opcode); break;
    case 0x06: MOVLS0((UINT16)opcode); break;
    case 0x0c: MOVBL0((UINT16)opcode); break;
    case 0x0d: MOVWL0((UINT16)opcode); break;
    case 0x0e: MOVLL0((UINT16)opcode); break;
    default: return false;
   }
   break;
  case 0x6000u:
   switch(lo) {
    case 0x00: MOVBL((UINT16)opcode); break;
    case 0x01: MOVWL((UINT16)opcode); break;
    case 0x02: MOVLL((UINT16)opcode); break;
    case 0x04: MOVBP((UINT16)opcode); break;
    case 0x05: MOVWP((UINT16)opcode); break;
    case 0x06: MOVLP((UINT16)opcode); break;
    default: return false;
   }
   break;
  case 0x2000u:
   switch(lo) {
    case 0x00: MOVBS((UINT16)opcode); break;
    case 0x01: MOVWS((UINT16)opcode); break;
    case 0x02: MOVLS((UINT16)opcode); break;
    case 0x04: MOVBM((UINT16)opcode); break;
    case 0x05: MOVWM((UINT16)opcode); break;
    case 0x06: MOVLM((UINT16)opcode); break;
    default: return false;
   }
   break;
  default: return false;
 }
 if(m_test_irq && !m_delay) sh4_check_pending_irq();
 EAT(1); // base instruction cost AFTER handler/IRQ, as in timerhack
#if SALVIA_CV1K_PROBE
 if(probeNow) {
  const unsigned long long probeEnd = salvia_cv1k_tick();
  if(probeStart && probeEnd) { salvia_cv1k_probe[8] += probeEnd - probeStart; ++salvia_cv1k_probe[9]; }
 }
#endif
 if(Count) {
  const unsigned elapsed = (unsigned)(before - m_sh4_icount);
  sh3_drc_work.movll_service_cycles += elapsed;
  if(device < 2) sh3_drc_work.device_service_cycles[device] += elapsed;
 }
 return true;
}
#endif
