// GENERISANO alatom tools/gen_params.py iz source/app/params.gui.json — NE MIJENJAJ RUČNO.
// Indeksi parametara za mf_dsp (bez JUCE-a). Redoslijed = ParamTable.inc.
#pragma once

namespace mf::dsp::pi
{
enum Id : int
{
    amp_a,
    amp_d,
    amp_r,
    amp_s,
    cal_age,
    cal_seed,
    cal_temp,
    cal_tol,
    cal_tune,
    cal_voiceVar,
    chaos_beta,
    chaos_rate,
    chaos_rho,
    chaos_sigma,
    drift_1_depth,
    drift_2_depth,
    drum_0_corrupt,
    drum_0_decay,
    drum_0_drive,
    drum_0_level,
    drum_0_model,
    drum_0_noise,
    drum_0_pan,
    drum_0_penv,
    drum_0_reso,
    drum_0_send,
    drum_0_tone,
    drum_0_trans,
    drum_0_tune,
    drum_1_corrupt,
    drum_1_decay,
    drum_1_drive,
    drum_1_level,
    drum_1_model,
    drum_1_noise,
    drum_1_pan,
    drum_1_penv,
    drum_1_reso,
    drum_1_send,
    drum_1_tone,
    drum_1_trans,
    drum_1_tune,
    drum_2_corrupt,
    drum_2_decay,
    drum_2_drive,
    drum_2_level,
    drum_2_model,
    drum_2_noise,
    drum_2_pan,
    drum_2_penv,
    drum_2_reso,
    drum_2_send,
    drum_2_tone,
    drum_2_trans,
    drum_2_tune,
    drum_3_corrupt,
    drum_3_decay,
    drum_3_drive,
    drum_3_level,
    drum_3_model,
    drum_3_noise,
    drum_3_pan,
    drum_3_penv,
    drum_3_reso,
    drum_3_send,
    drum_3_tone,
    drum_3_trans,
    drum_3_tune,
    drum_4_corrupt,
    drum_4_decay,
    drum_4_drive,
    drum_4_level,
    drum_4_model,
    drum_4_noise,
    drum_4_pan,
    drum_4_penv,
    drum_4_reso,
    drum_4_send,
    drum_4_tone,
    drum_4_trans,
    drum_4_tune,
    drum_5_corrupt,
    drum_5_decay,
    drum_5_drive,
    drum_5_level,
    drum_5_model,
    drum_5_noise,
    drum_5_pan,
    drum_5_penv,
    drum_5_reso,
    drum_5_send,
    drum_5_tone,
    drum_5_trans,
    drum_5_tune,
    drum_6_corrupt,
    drum_6_decay,
    drum_6_drive,
    drum_6_level,
    drum_6_model,
    drum_6_noise,
    drum_6_pan,
    drum_6_penv,
    drum_6_reso,
    drum_6_send,
    drum_6_tone,
    drum_6_trans,
    drum_6_tune,
    drum_7_corrupt,
    drum_7_decay,
    drum_7_drive,
    drum_7_level,
    drum_7_model,
    drum_7_noise,
    drum_7_pan,
    drum_7_penv,
    drum_7_reso,
    drum_7_send,
    drum_7_tone,
    drum_7_trans,
    drum_7_tune,
    dsp_adaptive,
    dsp_fft,
    dsp_grainLimit,
    dsp_grainVoices,
    dsp_os,
    dsp_osOffline,
    dsp_simd,
    e1_aging,
    e1_drift,
    e1_flt_cut,
    e1_flt_drive,
    e1_flt_env,
    e1_flt_hp,
    e1_flt_instab,
    e1_flt_key,
    e1_flt_res,
    e1_flt_selfosc,
    e1_flt_slope,
    e1_flt_type,
    e1_flt_vel,
    e1_instab,
    e1_leak,
    e1_noise,
    e1_oscA_detune,
    e1_oscA_level,
    e1_oscA_oct,
    e1_oscA_pw,
    e1_oscA_wave,
    e1_oscB_detune,
    e1_oscB_level,
    e1_oscB_oct,
    e1_oscB_pw,
    e1_oscB_wave,
    e1_ring,
    e1_sat,
    e1_sub,
    e1_sync,
    e1_thermal,
    e2_buf,
    e2_capture,
    e2_density,
    e2_frag,
    e2_freeze,
    e2_maxGrains,
    e2_mix,
    e2_overlap,
    e2_pitchRnd,
    e2_pos,
    e2_randPat,
    e2_reverse,
    e2_scatter,
    e2_size,
    e2_src,
    e2_stereo,
    e3_artif,
    e3_artif_on,
    e3_bits,
    e3_bits_on,
    e3_collapse,
    e3_collapse_on,
    e3_drop,
    e3_drop_on,
    e3_fold,
    e3_fold_on,
    e3_glitch,
    e3_glitch_on,
    e3_guard,
    e3_loss,
    e3_loss_on,
    e3_mix,
    e3_phase,
    e3_phase_on,
    e3_rate,
    e3_rate_on,
    e3_seed,
    e3_sfreeze,
    e3_sfreeze_on,
    e3_shift,
    e3_shift_on,
    e3_smear,
    e3_smear_on,
    e4_amount,
    e4_color,
    e4_dc,
    e4_delay,
    e4_instab,
    e4_limit,
    e4_modDepth,
    e4_modRate,
    e4_polarity,
    e4_reso,
    e4_sat,
    e4_scope,
    e4_xmod,
    env_0_a,
    env_0_d,
    env_0_r,
    env_0_s,
    env_1_a,
    env_1_d,
    env_1_r,
    env_1_s,
    env_2_a,
    env_2_d,
    env_2_r,
    env_2_s,
    env_3_a,
    env_3_d,
    env_3_r,
    env_3_s,
    env_curve,
    env_legato,
    env_loop,
    env_reset,
    env_velAmp,
    fb_0_0,
    fb_0_1,
    fb_0_2,
    fb_0_3,
    fb_1_0,
    fb_1_1,
    fb_1_2,
    fb_1_3,
    fb_2_0,
    fb_2_1,
    fb_2_2,
    fb_2_3,
    fb_3_0,
    fb_3_1,
    fb_3_2,
    fb_3_3,
    fenv_a,
    fenv_d,
    fenv_r,
    fenv_s,
    fx_0_bypass,
    fx_0_mix,
    fx_0_p0,
    fx_0_p1,
    fx_0_p10,
    fx_0_p11,
    fx_0_p2,
    fx_0_p3,
    fx_0_p4,
    fx_0_p5,
    fx_0_p6,
    fx_0_p7,
    fx_0_p8,
    fx_0_p9,
    fx_0_route,
    fx_0_type,
    fx_1_bypass,
    fx_1_mix,
    fx_1_p0,
    fx_1_p1,
    fx_1_p10,
    fx_1_p11,
    fx_1_p2,
    fx_1_p3,
    fx_1_p4,
    fx_1_p5,
    fx_1_p6,
    fx_1_p7,
    fx_1_p8,
    fx_1_p9,
    fx_1_route,
    fx_1_type,
    fx_2_bypass,
    fx_2_mix,
    fx_2_p0,
    fx_2_p1,
    fx_2_p10,
    fx_2_p11,
    fx_2_p2,
    fx_2_p3,
    fx_2_p4,
    fx_2_p5,
    fx_2_p6,
    fx_2_p7,
    fx_2_p8,
    fx_2_p9,
    fx_2_route,
    fx_2_type,
    fx_3_bypass,
    fx_3_mix,
    fx_3_p0,
    fx_3_p1,
    fx_3_p10,
    fx_3_p11,
    fx_3_p2,
    fx_3_p3,
    fx_3_p4,
    fx_3_p5,
    fx_3_p6,
    fx_3_p7,
    fx_3_p8,
    fx_3_p9,
    fx_3_route,
    fx_3_type,
    fx_4_bypass,
    fx_4_mix,
    fx_4_p0,
    fx_4_p1,
    fx_4_p10,
    fx_4_p11,
    fx_4_p2,
    fx_4_p3,
    fx_4_p4,
    fx_4_p5,
    fx_4_p6,
    fx_4_p7,
    fx_4_p8,
    fx_4_p9,
    fx_4_route,
    fx_4_type,
    fx_5_bypass,
    fx_5_mix,
    fx_5_p0,
    fx_5_p1,
    fx_5_p10,
    fx_5_p11,
    fx_5_p2,
    fx_5_p3,
    fx_5_p4,
    fx_5_p5,
    fx_5_p6,
    fx_5_p7,
    fx_5_p8,
    fx_5_p9,
    fx_5_route,
    fx_5_type,
    fx_6_bypass,
    fx_6_mix,
    fx_6_p0,
    fx_6_p1,
    fx_6_p10,
    fx_6_p11,
    fx_6_p2,
    fx_6_p3,
    fx_6_p4,
    fx_6_p5,
    fx_6_p6,
    fx_6_p7,
    fx_6_p8,
    fx_6_p9,
    fx_6_route,
    fx_6_type,
    fx_7_bypass,
    fx_7_mix,
    fx_7_p0,
    fx_7_p1,
    fx_7_p10,
    fx_7_p11,
    fx_7_p2,
    fx_7_p3,
    fx_7_p4,
    fx_7_p5,
    fx_7_p6,
    fx_7_p7,
    fx_7_p8,
    fx_7_p9,
    fx_7_route,
    fx_7_type,
    fx_dry,
    fx_in,
    fx_out,
    gen_complex,
    gen_density,
    gen_instab,
    gen_prob,
    gen_random,
    gen_repeat,
    gen_seed,
    gen_style,
    gen_swing,
    gen_variation,
    lfo_0_phase,
    lfo_0_rate,
    lfo_0_retrig,
    lfo_0_seed,
    lfo_0_shape,
    lfo_0_smooth,
    lfo_0_sync,
    lfo_1_phase,
    lfo_1_rate,
    lfo_1_retrig,
    lfo_1_seed,
    lfo_1_shape,
    lfo_1_smooth,
    lfo_1_sync,
    lfo_2_phase,
    lfo_2_rate,
    lfo_2_retrig,
    lfo_2_seed,
    lfo_2_shape,
    lfo_2_smooth,
    lfo_2_sync,
    lfo_3_phase,
    lfo_3_rate,
    lfo_3_retrig,
    lfo_3_seed,
    lfo_3_shape,
    lfo_3_smooth,
    lfo_3_sync,
    macro_chaos,
    macro_decay,
    macro_destruction,
    macro_feedback,
    macro_fragment,
    macro_instability,
    master_level,
    mfx_comp_att,
    mfx_comp_make,
    mfx_comp_mix,
    mfx_comp_on,
    mfx_comp_ratio,
    mfx_comp_rel,
    mfx_comp_thr,
    mfx_dly_fb,
    mfx_dly_mix,
    mfx_dly_mod,
    mfx_dly_on,
    mfx_dly_ping,
    mfx_dly_sync,
    mfx_dly_time,
    mfx_dly_tone,
    mfx_dly_width,
    mfx_eq_hi,
    mfx_eq_hiF,
    mfx_eq_lo,
    mfx_eq_loF,
    mfx_eq_mid,
    mfx_eq_midF,
    mfx_eq_on,
    mfx_rev_damp,
    mfx_rev_decay,
    mfx_rev_freeze,
    mfx_rev_mix,
    mfx_rev_on,
    mfx_rev_pre,
    mfx_rev_size,
    mfx_rev_width,
    mfx_sat_bias,
    mfx_sat_drive,
    mfx_sat_mix,
    mfx_sat_on,
    mfx_sat_tone,
    mfx_sat_type,
    midi_atCurve,
    midi_ch,
    midi_mpe,
    midi_mpeBend,
    midi_velCurve,
    midi_zone,
    mix_e1,
    mix_e1_on,
    mix_e2,
    mix_e2_on,
    mix_e3,
    mix_e3_on,
    mix_e4,
    mix_e4_on,
    mix_pan,
    mix_rhy,
    mm_0_amt,
    mm_0_dst,
    mm_0_on,
    mm_0_pol,
    mm_0_src,
    mm_1_amt,
    mm_1_dst,
    mm_1_on,
    mm_1_pol,
    mm_1_src,
    mm_10_amt,
    mm_10_dst,
    mm_10_on,
    mm_10_pol,
    mm_10_src,
    mm_11_amt,
    mm_11_dst,
    mm_11_on,
    mm_11_pol,
    mm_11_src,
    mm_12_amt,
    mm_12_dst,
    mm_12_on,
    mm_12_pol,
    mm_12_src,
    mm_13_amt,
    mm_13_dst,
    mm_13_on,
    mm_13_pol,
    mm_13_src,
    mm_14_amt,
    mm_14_dst,
    mm_14_on,
    mm_14_pol,
    mm_14_src,
    mm_15_amt,
    mm_15_dst,
    mm_15_on,
    mm_15_pol,
    mm_15_src,
    mm_16_amt,
    mm_16_dst,
    mm_16_on,
    mm_16_pol,
    mm_16_src,
    mm_17_amt,
    mm_17_dst,
    mm_17_on,
    mm_17_pol,
    mm_17_src,
    mm_18_amt,
    mm_18_dst,
    mm_18_on,
    mm_18_pol,
    mm_18_src,
    mm_19_amt,
    mm_19_dst,
    mm_19_on,
    mm_19_pol,
    mm_19_src,
    mm_2_amt,
    mm_2_dst,
    mm_2_on,
    mm_2_pol,
    mm_2_src,
    mm_20_amt,
    mm_20_dst,
    mm_20_on,
    mm_20_pol,
    mm_20_src,
    mm_21_amt,
    mm_21_dst,
    mm_21_on,
    mm_21_pol,
    mm_21_src,
    mm_22_amt,
    mm_22_dst,
    mm_22_on,
    mm_22_pol,
    mm_22_src,
    mm_23_amt,
    mm_23_dst,
    mm_23_on,
    mm_23_pol,
    mm_23_src,
    mm_3_amt,
    mm_3_dst,
    mm_3_on,
    mm_3_pol,
    mm_3_src,
    mm_4_amt,
    mm_4_dst,
    mm_4_on,
    mm_4_pol,
    mm_4_src,
    mm_5_amt,
    mm_5_dst,
    mm_5_on,
    mm_5_pol,
    mm_5_src,
    mm_6_amt,
    mm_6_dst,
    mm_6_on,
    mm_6_pol,
    mm_6_src,
    mm_7_amt,
    mm_7_dst,
    mm_7_on,
    mm_7_pol,
    mm_7_src,
    mm_8_amt,
    mm_8_dst,
    mm_8_on,
    mm_8_pol,
    mm_8_src,
    mm_9_amt,
    mm_9_dst,
    mm_9_on,
    mm_9_pol,
    mm_9_src,
    mod_seed,
    mode_malfunction,
    out_ceiling,
    out_dc,
    out_dither,
    out_limit,
    out_width,
    perf_profile,
    power,
    prob_1,
    prob_2,
    rmod_chaos,
    rmod_corr,
    rmod_cut,
    rmod_fb,
    rmod_fx,
    rmod_grain,
    rmod_master,
    rmod_pitch,
    rnd_1_rate,
    rnd_2_rate,
    rnd_3_rate,
    rnd_4_rate,
    rt_buscorr,
    rt_e1gran,
    rt_fxMode,
    rt_ret,
    rt_rhyBus,
    rt_rhygran,
    rt_sendA,
    rt_sendB,
    safe_dc,
    safe_limit,
    safe_mute,
    seq_human,
    seq_length,
    seq_mute_0,
    seq_mute_1,
    seq_mute_2,
    seq_mute_3,
    seq_mute_4,
    seq_mute_5,
    seq_mute_6,
    seq_mute_7,
    seq_poly,
    seq_res,
    seq_run,
    seq_swing,
    state_auto,
    state_current,
    state_intensity,
    state_time,
    trig_mode,
    trig_note,
    trig_quant,
    trig_target,
    voice_glide,
    voice_legato,
    voice_mode,
    voice_pbRange,
    voice_poly,
    voice_steal,
    voice_sustain,
    voice_uDetune,
    voice_uSpread,
    voice_unison,
    kCount
};

struct Meta { float min, max, def; bool log; };

inline constexpr Meta meta[kCount] = {
        { 0.1f, 10000.0f, 3.0f, true }, // amp.a
        { 1.0f, 10000.0f, 400.0f, true }, // amp.d
        { 1.0f, 20000.0f, 500.0f, true }, // amp.r
        { 0.0f, 1.0f, 0.7f, false }, // amp.s
        { 0.0f, 1.0f, 0.0f, false }, // cal.age
        { 0.0f, 9999.0f, 344.0f, false }, // cal.seed
        { 0.0f, 60.0f, 25.0f, false }, // cal.temp
        { 0.0f, 1.0f, 0.1f, false }, // cal.tol
        { 415.0f, 466.0f, 440.0f, false }, // cal.tune
        { 0.0f, 1.0f, 0.15f, false }, // cal.voiceVar
        { 0.5f, 5.0f, 2.67f, false }, // chaos.beta
        { 0.0f, 1.0f, 0.3f, false }, // chaos.rate
        { 10.0f, 50.0f, 28.0f, false }, // chaos.rho
        { 1.0f, 20.0f, 10.0f, false }, // chaos.sigma
        { 0.0f, 1.0f, 0.2f, false }, // drift.1.depth
        { 0.0f, 1.0f, 0.1f, false }, // drift.2.depth
        { 0.0f, 1.0f, 0.0f, false }, // drum.0.corrupt
        { 5.0f, 4000.0f, 350.0f, true }, // drum.0.decay
        { 0.0f, 1.0f, 0.15f, false }, // drum.0.drive
        { -48.0f, 6.0f, 0.0f, false }, // drum.0.level
        { 0.0f, 2.0f, 0.0f, false }, // drum.0.model
        { 0.0f, 1.0f, 0.0f, false }, // drum.0.noise
        { -1.0f, 1.0f, 0.0f, false }, // drum.0.pan
        { 0.0f, 1.0f, 0.6f, false }, // drum.0.penv
        { 0.0f, 1.0f, 0.2f, false }, // drum.0.reso
        { 0.0f, 1.0f, 0.0f, false }, // drum.0.send
        { 0.0f, 1.0f, 0.5f, false }, // drum.0.tone
        { 0.0f, 1.0f, 0.4f, false }, // drum.0.trans
        { -24.0f, 24.0f, 0.0f, false }, // drum.0.tune
        { 0.0f, 1.0f, 0.0f, false }, // drum.1.corrupt
        { 5.0f, 4000.0f, 350.0f, true }, // drum.1.decay
        { 0.0f, 1.0f, 0.15f, false }, // drum.1.drive
        { -48.0f, 6.0f, 0.0f, false }, // drum.1.level
        { 0.0f, 2.0f, 0.0f, false }, // drum.1.model
        { 0.0f, 1.0f, 0.6f, false }, // drum.1.noise
        { -1.0f, 1.0f, 0.0f, false }, // drum.1.pan
        { 0.0f, 1.0f, 0.1f, false }, // drum.1.penv
        { 0.0f, 1.0f, 0.2f, false }, // drum.1.reso
        { 0.0f, 1.0f, 0.0f, false }, // drum.1.send
        { 0.0f, 1.0f, 0.5f, false }, // drum.1.tone
        { 0.0f, 1.0f, 0.4f, false }, // drum.1.trans
        { -24.0f, 24.0f, 0.0f, false }, // drum.1.tune
        { 0.0f, 1.0f, 0.0f, false }, // drum.2.corrupt
        { 5.0f, 4000.0f, 60.0f, true }, // drum.2.decay
        { 0.0f, 1.0f, 0.15f, false }, // drum.2.drive
        { -48.0f, 6.0f, 0.0f, false }, // drum.2.level
        { 0.0f, 2.0f, 0.0f, false }, // drum.2.model
        { 0.0f, 1.0f, 0.9f, false }, // drum.2.noise
        { -1.0f, 1.0f, 0.0f, false }, // drum.2.pan
        { 0.0f, 1.0f, 0.1f, false }, // drum.2.penv
        { 0.0f, 1.0f, 0.2f, false }, // drum.2.reso
        { 0.0f, 1.0f, 0.0f, false }, // drum.2.send
        { 0.0f, 1.0f, 0.5f, false }, // drum.2.tone
        { 0.0f, 1.0f, 0.4f, false }, // drum.2.trans
        { -24.0f, 24.0f, 0.0f, false }, // drum.2.tune
        { 0.0f, 1.0f, 0.0f, false }, // drum.3.corrupt
        { 5.0f, 4000.0f, 350.0f, true }, // drum.3.decay
        { 0.0f, 1.0f, 0.15f, false }, // drum.3.drive
        { -48.0f, 6.0f, 0.0f, false }, // drum.3.level
        { 0.0f, 2.0f, 0.0f, false }, // drum.3.model
        { 0.0f, 1.0f, 0.8f, false }, // drum.3.noise
        { -1.0f, 1.0f, 0.0f, false }, // drum.3.pan
        { 0.0f, 1.0f, 0.1f, false }, // drum.3.penv
        { 0.0f, 1.0f, 0.2f, false }, // drum.3.reso
        { 0.0f, 1.0f, 0.0f, false }, // drum.3.send
        { 0.0f, 1.0f, 0.5f, false }, // drum.3.tone
        { 0.0f, 1.0f, 0.4f, false }, // drum.3.trans
        { -24.0f, 24.0f, 0.0f, false }, // drum.3.tune
        { 0.0f, 1.0f, 0.0f, false }, // drum.4.corrupt
        { 5.0f, 4000.0f, 350.0f, true }, // drum.4.decay
        { 0.0f, 1.0f, 0.15f, false }, // drum.4.drive
        { -48.0f, 6.0f, 0.0f, false }, // drum.4.level
        { 0.0f, 2.0f, 0.0f, false }, // drum.4.model
        { 0.0f, 1.0f, 0.0f, false }, // drum.4.noise
        { -1.0f, 1.0f, 0.0f, false }, // drum.4.pan
        { 0.0f, 1.0f, 0.1f, false }, // drum.4.penv
        { 0.0f, 1.0f, 0.2f, false }, // drum.4.reso
        { 0.0f, 1.0f, 0.0f, false }, // drum.4.send
        { 0.0f, 1.0f, 0.5f, false }, // drum.4.tone
        { 0.0f, 1.0f, 0.4f, false }, // drum.4.trans
        { -24.0f, 24.0f, 0.0f, false }, // drum.4.tune
        { 0.0f, 1.0f, 0.0f, false }, // drum.5.corrupt
        { 5.0f, 4000.0f, 350.0f, true }, // drum.5.decay
        { 0.0f, 1.0f, 0.15f, false }, // drum.5.drive
        { -48.0f, 6.0f, 0.0f, false }, // drum.5.level
        { 0.0f, 2.0f, 0.0f, false }, // drum.5.model
        { 0.0f, 1.0f, 0.1f, false }, // drum.5.noise
        { -1.0f, 1.0f, 0.0f, false }, // drum.5.pan
        { 0.0f, 1.0f, 0.1f, false }, // drum.5.penv
        { 0.0f, 1.0f, 0.2f, false }, // drum.5.reso
        { 0.0f, 1.0f, 0.0f, false }, // drum.5.send
        { 0.0f, 1.0f, 0.5f, false }, // drum.5.tone
        { 0.0f, 1.0f, 0.4f, false }, // drum.5.trans
        { -24.0f, 24.0f, 0.0f, false }, // drum.5.tune
        { 0.0f, 1.0f, 0.0f, false }, // drum.6.corrupt
        { 5.0f, 4000.0f, 350.0f, true }, // drum.6.decay
        { 0.0f, 1.0f, 0.15f, false }, // drum.6.drive
        { -48.0f, 6.0f, 0.0f, false }, // drum.6.level
        { 0.0f, 2.0f, 0.0f, false }, // drum.6.model
        { 0.0f, 1.0f, 0.5f, false }, // drum.6.noise
        { -1.0f, 1.0f, 0.0f, false }, // drum.6.pan
        { 0.0f, 1.0f, 0.1f, false }, // drum.6.penv
        { 0.0f, 1.0f, 0.2f, false }, // drum.6.reso
        { 0.0f, 1.0f, 0.0f, false }, // drum.6.send
        { 0.0f, 1.0f, 0.5f, false }, // drum.6.tone
        { 0.0f, 1.0f, 0.4f, false }, // drum.6.trans
        { -24.0f, 24.0f, 0.0f, false }, // drum.6.tune
        { 0.0f, 1.0f, 0.6f, false }, // drum.7.corrupt
        { 5.0f, 4000.0f, 350.0f, true }, // drum.7.decay
        { 0.0f, 1.0f, 0.15f, false }, // drum.7.drive
        { -48.0f, 6.0f, 0.0f, false }, // drum.7.level
        { 0.0f, 2.0f, 0.0f, false }, // drum.7.model
        { 0.0f, 1.0f, 0.3f, false }, // drum.7.noise
        { -1.0f, 1.0f, 0.0f, false }, // drum.7.pan
        { 0.0f, 1.0f, 0.1f, false }, // drum.7.penv
        { 0.0f, 1.0f, 0.2f, false }, // drum.7.reso
        { 0.0f, 1.0f, 0.0f, false }, // drum.7.send
        { 0.0f, 1.0f, 0.5f, false }, // drum.7.tone
        { 0.0f, 1.0f, 0.4f, false }, // drum.7.trans
        { -24.0f, 24.0f, 0.0f, false }, // drum.7.tune
        { 0.0f, 1.0f, 1.0f, false }, // dsp.adaptive
        { 0.0f, 3.0f, 2.0f, false }, // dsp.fft
        { 16.0f, 1024.0f, 256.0f, false }, // dsp.grainLimit
        { 1.0f, 32.0f, 8.0f, false }, // dsp.grainVoices
        { 0.0f, 3.0f, 1.0f, false }, // dsp.os
        { 0.0f, 1.0f, 1.0f, false }, // dsp.osOffline
        { 0.0f, 1.0f, 1.0f, false }, // dsp.simd
        { 0.0f, 1.0f, 0.0f, false }, // e1.aging
        { 0.0f, 1.0f, 0.15f, false }, // e1.drift
        { 20.0f, 20000.0f, 2400.0f, true }, // e1.flt.cut
        { 0.0f, 1.0f, 0.1f, false }, // e1.flt.drive
        { -1.0f, 1.0f, 0.3f, false }, // e1.flt.env
        { 20.0f, 2000.0f, 20.0f, true }, // e1.flt.hp
        { 0.0f, 1.0f, 0.0f, false }, // e1.flt.instab
        { 0.0f, 1.0f, 0.5f, false }, // e1.flt.key
        { 0.0f, 1.0f, 0.25f, false }, // e1.flt.res
        { 0.0f, 1.0f, 0.0f, false }, // e1.flt.selfosc
        { 0.0f, 1.0f, 1.0f, false }, // e1.flt.slope
        { 0.0f, 3.0f, 0.0f, false }, // e1.flt.type
        { 0.0f, 1.0f, 0.2f, false }, // e1.flt.vel
        { 0.0f, 1.0f, 0.1f, false }, // e1.instab
        { 0.0f, 1.0f, 0.0f, false }, // e1.leak
        { 0.0f, 1.0f, 0.0f, false }, // e1.noise
        { -1.0f, 1.0f, 0.0f, false }, // e1.oscA.detune
        { 0.0f, 1.0f, 0.8f, false }, // e1.oscA.level
        { -3.0f, 3.0f, 0.0f, false }, // e1.oscA.oct
        { 0.0f, 1.0f, 0.5f, false }, // e1.oscA.pw
        { 0.0f, 4.0f, 0.0f, false }, // e1.oscA.wave
        { -1.0f, 1.0f, 0.0f, false }, // e1.oscB.detune
        { 0.0f, 1.0f, 0.0f, false }, // e1.oscB.level
        { -3.0f, 3.0f, 0.0f, false }, // e1.oscB.oct
        { 0.0f, 1.0f, 0.5f, false }, // e1.oscB.pw
        { 0.0f, 4.0f, 0.0f, false }, // e1.oscB.wave
        { 0.0f, 1.0f, 0.0f, false }, // e1.ring
        { 0.0f, 1.0f, 0.2f, false }, // e1.sat
        { 0.0f, 1.0f, 0.0f, false }, // e1.sub
        { 0.0f, 1.0f, 0.0f, false }, // e1.sync
        { 0.0f, 1.0f, 0.05f, false }, // e1.thermal
        { 0.25f, 8.0f, 2.0f, false }, // e2.buf
        { 0.0f, 1.0f, 1.0f, false }, // e2.capture
        { 1.0f, 200.0f, 24.0f, false }, // e2.density
        { 0.0f, 1.0f, 0.0f, false }, // e2.frag
        { 0.0f, 1.0f, 0.0f, false }, // e2.freeze
        { 8.0f, 512.0f, 128.0f, false }, // e2.maxGrains
        { 0.0f, 1.0f, 0.5f, false }, // e2.mix
        { 0.0f, 1.0f, 0.5f, false }, // e2.overlap
        { 0.0f, 24.0f, 0.0f, false }, // e2.pitchRnd
        { 0.0f, 1.0f, 0.3f, false }, // e2.pos
        { 0.0f, 1.0f, 0.0f, false }, // e2.randPat
        { 0.0f, 1.0f, 0.0f, false }, // e2.reverse
        { 0.0f, 1.0f, 0.2f, false }, // e2.scatter
        { 2.0f, 500.0f, 60.0f, true }, // e2.size
        { 0.0f, 3.0f, 0.0f, false }, // e2.src
        { 0.0f, 1.0f, 0.6f, false }, // e2.stereo
        { 0.0f, 1.0f, 0.0f, false }, // e3.artif
        { 0.0f, 1.0f, 1.0f, false }, // e3.artif.on
        { 1.0f, 24.0f, 24.0f, false }, // e3.bits
        { 0.0f, 1.0f, 1.0f, false }, // e3.bits.on
        { 0.0f, 1.0f, 0.0f, false }, // e3.collapse
        { 0.0f, 1.0f, 1.0f, false }, // e3.collapse.on
        { 0.0f, 1.0f, 0.0f, false }, // e3.drop
        { 0.0f, 1.0f, 1.0f, false }, // e3.drop.on
        { 0.0f, 1.0f, 0.0f, false }, // e3.fold
        { 0.0f, 1.0f, 1.0f, false }, // e3.fold.on
        { 0.0f, 1.0f, 0.0f, false }, // e3.glitch
        { 0.0f, 1.0f, 1.0f, false }, // e3.glitch.on
        { 0.0f, 1.0f, 1.0f, false }, // e3.guard
        { 0.0f, 1.0f, 0.0f, false }, // e3.loss
        { 0.0f, 1.0f, 1.0f, false }, // e3.loss.on
        { 0.0f, 1.0f, 1.0f, false }, // e3.mix
        { 0.0f, 1.0f, 0.0f, false }, // e3.phase
        { 0.0f, 1.0f, 1.0f, false }, // e3.phase.on
        { 0.0f, 1.0f, 0.0f, false }, // e3.rate
        { 0.0f, 1.0f, 1.0f, false }, // e3.rate.on
        { 0.0f, 9999.0f, 1337.0f, false }, // e3.seed
        { 0.0f, 1.0f, 0.0f, false }, // e3.sfreeze
        { 0.0f, 1.0f, 1.0f, false }, // e3.sfreeze.on
        { -1.0f, 1.0f, 0.0f, false }, // e3.shift
        { 0.0f, 1.0f, 1.0f, false }, // e3.shift.on
        { 0.0f, 1.0f, 0.0f, false }, // e3.smear
        { 0.0f, 1.0f, 1.0f, false }, // e3.smear.on
        { 0.0f, 1.0f, 0.2f, false }, // e4.amount
        { -1.0f, 1.0f, 0.0f, false }, // e4.color
        { 0.0f, 1.0f, 1.0f, false }, // e4.dc
        { 0.1f, 2000.0f, 12.0f, true }, // e4.delay
        { 0.0f, 1.0f, 0.0f, false }, // e4.instab
        { 0.0f, 1.0f, 1.0f, false }, // e4.limit
        { 0.0f, 1.0f, 0.0f, false }, // e4.modDepth
        { 0.01f, 40.0f, 0.5f, true }, // e4.modRate
        { 0.0f, 1.0f, 1.0f, false }, // e4.polarity
        { 0.0f, 1.0f, 0.3f, false }, // e4.reso
        { 0.0f, 1.0f, 0.3f, false }, // e4.sat
        { 0.0f, 1.0f, 1.0f, false }, // e4.scope
        { 0.0f, 1.0f, 0.0f, false }, // e4.xmod
        { 0.1f, 10000.0f, 4.0f, true }, // env.0.a
        { 1.0f, 10000.0f, 300.0f, true }, // env.0.d
        { 1.0f, 20000.0f, 600.0f, true }, // env.0.r
        { 0.0f, 1.0f, 0.6f, false }, // env.0.s
        { 0.1f, 10000.0f, 4.0f, true }, // env.1.a
        { 1.0f, 10000.0f, 300.0f, true }, // env.1.d
        { 1.0f, 20000.0f, 600.0f, true }, // env.1.r
        { 0.0f, 1.0f, 0.6f, false }, // env.1.s
        { 0.1f, 10000.0f, 4.0f, true }, // env.2.a
        { 1.0f, 10000.0f, 300.0f, true }, // env.2.d
        { 1.0f, 20000.0f, 600.0f, true }, // env.2.r
        { 0.0f, 1.0f, 0.6f, false }, // env.2.s
        { 0.1f, 10000.0f, 4.0f, true }, // env.3.a
        { 1.0f, 10000.0f, 300.0f, true }, // env.3.d
        { 1.0f, 20000.0f, 600.0f, true }, // env.3.r
        { 0.0f, 1.0f, 0.6f, false }, // env.3.s
        { -1.0f, 1.0f, 0.0f, false }, // env.curve
        { 0.0f, 1.0f, 0.0f, false }, // env.legato
        { 0.0f, 1.0f, 0.0f, false }, // env.loop
        { 0.0f, 1.0f, 1.0f, false }, // env.reset
        { 0.0f, 1.0f, 0.6f, false }, // env.velAmp
        { -1.0f, 1.0f, 0.0f, false }, // fb.0.0
        { -1.0f, 1.0f, 0.0f, false }, // fb.0.1
        { -1.0f, 1.0f, 0.0f, false }, // fb.0.2
        { -1.0f, 1.0f, 0.0f, false }, // fb.0.3
        { -1.0f, 1.0f, 0.0f, false }, // fb.1.0
        { -1.0f, 1.0f, 0.0f, false }, // fb.1.1
        { -1.0f, 1.0f, 0.0f, false }, // fb.1.2
        { -1.0f, 1.0f, 0.0f, false }, // fb.1.3
        { -1.0f, 1.0f, 0.0f, false }, // fb.2.0
        { -1.0f, 1.0f, 0.0f, false }, // fb.2.1
        { -1.0f, 1.0f, 0.0f, false }, // fb.2.2
        { -1.0f, 1.0f, 0.0f, false }, // fb.2.3
        { -1.0f, 1.0f, 0.25f, false }, // fb.3.0
        { -1.0f, 1.0f, 0.0f, false }, // fb.3.1
        { -1.0f, 1.0f, 0.0f, false }, // fb.3.2
        { -1.0f, 1.0f, 0.0f, false }, // fb.3.3
        { 0.1f, 10000.0f, 2.0f, true }, // fenv.a
        { 1.0f, 10000.0f, 350.0f, true }, // fenv.d
        { 1.0f, 20000.0f, 400.0f, true }, // fenv.r
        { 0.0f, 1.0f, 0.2f, false }, // fenv.s
        { 0.0f, 1.0f, 0.0f, false }, // fx.0.bypass
        { 0.0f, 1.0f, 0.35f, false }, // fx.0.mix
        { 0.0f, 1.0f, 0.5f, false }, // fx.0.p0
        { 0.0f, 1.0f, 0.5f, false }, // fx.0.p1
        { 0.0f, 1.0f, 0.5f, false }, // fx.0.p10
        { 0.0f, 1.0f, 0.5f, false }, // fx.0.p11
        { 0.0f, 1.0f, 0.5f, false }, // fx.0.p2
        { 0.0f, 1.0f, 0.5f, false }, // fx.0.p3
        { 0.0f, 1.0f, 0.5f, false }, // fx.0.p4
        { 0.0f, 1.0f, 0.5f, false }, // fx.0.p5
        { 0.0f, 1.0f, 0.5f, false }, // fx.0.p6
        { 0.0f, 1.0f, 0.5f, false }, // fx.0.p7
        { 0.0f, 1.0f, 0.5f, false }, // fx.0.p8
        { 0.0f, 1.0f, 0.5f, false }, // fx.0.p9
        { 0.0f, 1.0f, 0.0f, false }, // fx.0.route
        { 0.0f, 2.0f, 1.0f, false }, // fx.0.type
        { 0.0f, 1.0f, 0.0f, false }, // fx.1.bypass
        { 0.0f, 1.0f, 0.35f, false }, // fx.1.mix
        { 0.0f, 1.0f, 0.5f, false }, // fx.1.p0
        { 0.0f, 1.0f, 0.5f, false }, // fx.1.p1
        { 0.0f, 1.0f, 0.5f, false }, // fx.1.p10
        { 0.0f, 1.0f, 0.5f, false }, // fx.1.p11
        { 0.0f, 1.0f, 0.5f, false }, // fx.1.p2
        { 0.0f, 1.0f, 0.5f, false }, // fx.1.p3
        { 0.0f, 1.0f, 0.5f, false }, // fx.1.p4
        { 0.0f, 1.0f, 0.5f, false }, // fx.1.p5
        { 0.0f, 1.0f, 0.5f, false }, // fx.1.p6
        { 0.0f, 1.0f, 0.5f, false }, // fx.1.p7
        { 0.0f, 1.0f, 0.5f, false }, // fx.1.p8
        { 0.0f, 1.0f, 0.5f, false }, // fx.1.p9
        { 0.0f, 1.0f, 0.0f, false }, // fx.1.route
        { 0.0f, 2.0f, 2.0f, false }, // fx.1.type
        { 0.0f, 1.0f, 0.0f, false }, // fx.2.bypass
        { 0.0f, 1.0f, 0.35f, false }, // fx.2.mix
        { 0.0f, 1.0f, 0.5f, false }, // fx.2.p0
        { 0.0f, 1.0f, 0.5f, false }, // fx.2.p1
        { 0.0f, 1.0f, 0.5f, false }, // fx.2.p10
        { 0.0f, 1.0f, 0.5f, false }, // fx.2.p11
        { 0.0f, 1.0f, 0.5f, false }, // fx.2.p2
        { 0.0f, 1.0f, 0.5f, false }, // fx.2.p3
        { 0.0f, 1.0f, 0.5f, false }, // fx.2.p4
        { 0.0f, 1.0f, 0.5f, false }, // fx.2.p5
        { 0.0f, 1.0f, 0.5f, false }, // fx.2.p6
        { 0.0f, 1.0f, 0.5f, false }, // fx.2.p7
        { 0.0f, 1.0f, 0.5f, false }, // fx.2.p8
        { 0.0f, 1.0f, 0.5f, false }, // fx.2.p9
        { 0.0f, 1.0f, 0.0f, false }, // fx.2.route
        { 0.0f, 2.0f, 0.0f, false }, // fx.2.type
        { 0.0f, 1.0f, 0.0f, false }, // fx.3.bypass
        { 0.0f, 1.0f, 0.35f, false }, // fx.3.mix
        { 0.0f, 1.0f, 0.5f, false }, // fx.3.p0
        { 0.0f, 1.0f, 0.5f, false }, // fx.3.p1
        { 0.0f, 1.0f, 0.5f, false }, // fx.3.p10
        { 0.0f, 1.0f, 0.5f, false }, // fx.3.p11
        { 0.0f, 1.0f, 0.5f, false }, // fx.3.p2
        { 0.0f, 1.0f, 0.5f, false }, // fx.3.p3
        { 0.0f, 1.0f, 0.5f, false }, // fx.3.p4
        { 0.0f, 1.0f, 0.5f, false }, // fx.3.p5
        { 0.0f, 1.0f, 0.5f, false }, // fx.3.p6
        { 0.0f, 1.0f, 0.5f, false }, // fx.3.p7
        { 0.0f, 1.0f, 0.5f, false }, // fx.3.p8
        { 0.0f, 1.0f, 0.5f, false }, // fx.3.p9
        { 0.0f, 1.0f, 0.0f, false }, // fx.3.route
        { 0.0f, 2.0f, 0.0f, false }, // fx.3.type
        { 0.0f, 1.0f, 0.0f, false }, // fx.4.bypass
        { 0.0f, 1.0f, 0.35f, false }, // fx.4.mix
        { 0.0f, 1.0f, 0.5f, false }, // fx.4.p0
        { 0.0f, 1.0f, 0.5f, false }, // fx.4.p1
        { 0.0f, 1.0f, 0.5f, false }, // fx.4.p10
        { 0.0f, 1.0f, 0.5f, false }, // fx.4.p11
        { 0.0f, 1.0f, 0.5f, false }, // fx.4.p2
        { 0.0f, 1.0f, 0.5f, false }, // fx.4.p3
        { 0.0f, 1.0f, 0.5f, false }, // fx.4.p4
        { 0.0f, 1.0f, 0.5f, false }, // fx.4.p5
        { 0.0f, 1.0f, 0.5f, false }, // fx.4.p6
        { 0.0f, 1.0f, 0.5f, false }, // fx.4.p7
        { 0.0f, 1.0f, 0.5f, false }, // fx.4.p8
        { 0.0f, 1.0f, 0.5f, false }, // fx.4.p9
        { 0.0f, 1.0f, 0.0f, false }, // fx.4.route
        { 0.0f, 2.0f, 0.0f, false }, // fx.4.type
        { 0.0f, 1.0f, 0.0f, false }, // fx.5.bypass
        { 0.0f, 1.0f, 0.35f, false }, // fx.5.mix
        { 0.0f, 1.0f, 0.5f, false }, // fx.5.p0
        { 0.0f, 1.0f, 0.5f, false }, // fx.5.p1
        { 0.0f, 1.0f, 0.5f, false }, // fx.5.p10
        { 0.0f, 1.0f, 0.5f, false }, // fx.5.p11
        { 0.0f, 1.0f, 0.5f, false }, // fx.5.p2
        { 0.0f, 1.0f, 0.5f, false }, // fx.5.p3
        { 0.0f, 1.0f, 0.5f, false }, // fx.5.p4
        { 0.0f, 1.0f, 0.5f, false }, // fx.5.p5
        { 0.0f, 1.0f, 0.5f, false }, // fx.5.p6
        { 0.0f, 1.0f, 0.5f, false }, // fx.5.p7
        { 0.0f, 1.0f, 0.5f, false }, // fx.5.p8
        { 0.0f, 1.0f, 0.5f, false }, // fx.5.p9
        { 0.0f, 1.0f, 0.0f, false }, // fx.5.route
        { 0.0f, 2.0f, 0.0f, false }, // fx.5.type
        { 0.0f, 1.0f, 0.0f, false }, // fx.6.bypass
        { 0.0f, 1.0f, 0.35f, false }, // fx.6.mix
        { 0.0f, 1.0f, 0.5f, false }, // fx.6.p0
        { 0.0f, 1.0f, 0.5f, false }, // fx.6.p1
        { 0.0f, 1.0f, 0.5f, false }, // fx.6.p10
        { 0.0f, 1.0f, 0.5f, false }, // fx.6.p11
        { 0.0f, 1.0f, 0.5f, false }, // fx.6.p2
        { 0.0f, 1.0f, 0.5f, false }, // fx.6.p3
        { 0.0f, 1.0f, 0.5f, false }, // fx.6.p4
        { 0.0f, 1.0f, 0.5f, false }, // fx.6.p5
        { 0.0f, 1.0f, 0.5f, false }, // fx.6.p6
        { 0.0f, 1.0f, 0.5f, false }, // fx.6.p7
        { 0.0f, 1.0f, 0.5f, false }, // fx.6.p8
        { 0.0f, 1.0f, 0.5f, false }, // fx.6.p9
        { 0.0f, 1.0f, 0.0f, false }, // fx.6.route
        { 0.0f, 2.0f, 0.0f, false }, // fx.6.type
        { 0.0f, 1.0f, 0.0f, false }, // fx.7.bypass
        { 0.0f, 1.0f, 0.35f, false }, // fx.7.mix
        { 0.0f, 1.0f, 0.5f, false }, // fx.7.p0
        { 0.0f, 1.0f, 0.5f, false }, // fx.7.p1
        { 0.0f, 1.0f, 0.5f, false }, // fx.7.p10
        { 0.0f, 1.0f, 0.5f, false }, // fx.7.p11
        { 0.0f, 1.0f, 0.5f, false }, // fx.7.p2
        { 0.0f, 1.0f, 0.5f, false }, // fx.7.p3
        { 0.0f, 1.0f, 0.5f, false }, // fx.7.p4
        { 0.0f, 1.0f, 0.5f, false }, // fx.7.p5
        { 0.0f, 1.0f, 0.5f, false }, // fx.7.p6
        { 0.0f, 1.0f, 0.5f, false }, // fx.7.p7
        { 0.0f, 1.0f, 0.5f, false }, // fx.7.p8
        { 0.0f, 1.0f, 0.5f, false }, // fx.7.p9
        { 0.0f, 1.0f, 0.0f, false }, // fx.7.route
        { 0.0f, 2.0f, 0.0f, false }, // fx.7.type
        { 0.0f, 1.0f, 1.0f, false }, // fx.dry
        { -24.0f, 12.0f, 0.0f, false }, // fx.in
        { -24.0f, 12.0f, 0.0f, false }, // fx.out
        { 0.0f, 1.0f, 0.4f, false }, // gen.complex
        { 0.0f, 1.0f, 0.5f, false }, // gen.density
        { 0.0f, 1.0f, 0.2f, false }, // gen.instab
        { 0.0f, 1.0f, 0.8f, false }, // gen.prob
        { 0.0f, 1.0f, 0.3f, false }, // gen.random
        { 0.0f, 1.0f, 0.6f, false }, // gen.repeat
        { 0.0f, 99999.0f, 4219.0f, false }, // gen.seed
        { 0.0f, 8.0f, 0.0f, false }, // gen.style
        { 0.0f, 1.0f, 0.1f, false }, // gen.swing
        { 0.0f, 1.0f, 0.3f, false }, // gen.variation
        { 0.0f, 360.0f, 0.0f, false }, // lfo.0.phase
        { 0.01f, 50.0f, 0.5f, true }, // lfo.0.rate
        { 0.0f, 1.0f, 0.0f, false }, // lfo.0.retrig
        { 0.0f, 999.0f, 17.0f, false }, // lfo.0.seed
        { 0.0f, 7.0f, 0.0f, false }, // lfo.0.shape
        { 0.0f, 1.0f, 0.0f, false }, // lfo.0.smooth
        { 0.0f, 1.0f, 0.0f, false }, // lfo.0.sync
        { 0.0f, 360.0f, 0.0f, false }, // lfo.1.phase
        { 0.01f, 50.0f, 2.0f, true }, // lfo.1.rate
        { 0.0f, 1.0f, 0.0f, false }, // lfo.1.retrig
        { 0.0f, 999.0f, 18.0f, false }, // lfo.1.seed
        { 0.0f, 7.0f, 1.0f, false }, // lfo.1.shape
        { 0.0f, 1.0f, 0.0f, false }, // lfo.1.smooth
        { 0.0f, 1.0f, 0.0f, false }, // lfo.1.sync
        { 0.0f, 360.0f, 0.0f, false }, // lfo.2.phase
        { 0.01f, 50.0f, 0.12f, true }, // lfo.2.rate
        { 0.0f, 1.0f, 0.0f, false }, // lfo.2.retrig
        { 0.0f, 999.0f, 19.0f, false }, // lfo.2.seed
        { 0.0f, 7.0f, 2.0f, false }, // lfo.2.shape
        { 0.0f, 1.0f, 0.0f, false }, // lfo.2.smooth
        { 0.0f, 1.0f, 0.0f, false }, // lfo.2.sync
        { 0.0f, 360.0f, 0.0f, false }, // lfo.3.phase
        { 0.01f, 50.0f, 7.0f, true }, // lfo.3.rate
        { 0.0f, 1.0f, 0.0f, false }, // lfo.3.retrig
        { 0.0f, 999.0f, 20.0f, false }, // lfo.3.seed
        { 0.0f, 7.0f, 3.0f, false }, // lfo.3.shape
        { 0.0f, 1.0f, 0.0f, false }, // lfo.3.smooth
        { 0.0f, 1.0f, 0.0f, false }, // lfo.3.sync
        { 0.0f, 1.0f, 0.0f, false }, // macro.chaos
        { 0.0f, 1.0f, 0.0f, false }, // macro.decay
        { 0.0f, 1.0f, 0.0f, false }, // macro.destruction
        { 0.0f, 1.0f, 0.0f, false }, // macro.feedback
        { 0.0f, 1.0f, 0.0f, false }, // macro.fragment
        { 0.0f, 1.0f, 0.0f, false }, // macro.instability
        { -60.0f, 6.0f, 0.0f, false }, // master.level
        { 0.1f, 100.0f, 10.0f, true }, // mfx.comp.att
        { 0.0f, 24.0f, 2.0f, false }, // mfx.comp.make
        { 0.0f, 1.0f, 1.0f, false }, // mfx.comp.mix
        { 0.0f, 1.0f, 1.0f, false }, // mfx.comp.on
        { 1.0f, 20.0f, 3.0f, false }, // mfx.comp.ratio
        { 10.0f, 2000.0f, 150.0f, true }, // mfx.comp.rel
        { -48.0f, 0.0f, -14.0f, false }, // mfx.comp.thr
        { 0.0f, 1.0f, 0.35f, false }, // mfx.dly.fb
        { 0.0f, 1.0f, 0.2f, false }, // mfx.dly.mix
        { 0.0f, 1.0f, 0.1f, false }, // mfx.dly.mod
        { 0.0f, 1.0f, 0.0f, false }, // mfx.dly.on
        { 0.0f, 1.0f, 0.0f, false }, // mfx.dly.ping
        { 0.0f, 1.0f, 1.0f, false }, // mfx.dly.sync
        { 1.0f, 2000.0f, 375.0f, true }, // mfx.dly.time
        { -1.0f, 1.0f, -0.2f, false }, // mfx.dly.tone
        { 0.0f, 1.0f, 0.6f, false }, // mfx.dly.width
        { -12.0f, 12.0f, 0.0f, false }, // mfx.eq.hi
        { 2000.0f, 16000.0f, 6000.0f, true }, // mfx.eq.hiF
        { -12.0f, 12.0f, 0.0f, false }, // mfx.eq.lo
        { 30.0f, 500.0f, 120.0f, true }, // mfx.eq.loF
        { -12.0f, 12.0f, 0.0f, false }, // mfx.eq.mid
        { 200.0f, 8000.0f, 1200.0f, true }, // mfx.eq.midF
        { 0.0f, 1.0f, 1.0f, false }, // mfx.eq.on
        { 0.0f, 1.0f, 0.4f, false }, // mfx.rev.damp
        { 0.2f, 20.0f, 2.8f, true }, // mfx.rev.decay
        { 0.0f, 1.0f, 0.0f, false }, // mfx.rev.freeze
        { 0.0f, 1.0f, 0.22f, false }, // mfx.rev.mix
        { 0.0f, 1.0f, 1.0f, false }, // mfx.rev.on
        { 0.0f, 250.0f, 18.0f, false }, // mfx.rev.pre
        { 0.0f, 1.0f, 0.6f, false }, // mfx.rev.size
        { 0.0f, 1.0f, 0.8f, false }, // mfx.rev.width
        { -1.0f, 1.0f, 0.0f, false }, // mfx.sat.bias
        { 0.0f, 1.0f, 0.2f, false }, // mfx.sat.drive
        { 0.0f, 1.0f, 1.0f, false }, // mfx.sat.mix
        { 0.0f, 1.0f, 0.0f, false }, // mfx.sat.on
        { -1.0f, 1.0f, 0.0f, false }, // mfx.sat.tone
        { 0.0f, 1.0f, 0.0f, false }, // mfx.sat.type
        { -1.0f, 1.0f, 0.0f, false }, // midi.atCurve
        { 0.0f, 16.0f, 0.0f, false }, // midi.ch
        { 0.0f, 1.0f, 0.0f, false }, // midi.mpe
        { 1.0f, 96.0f, 48.0f, false }, // midi.mpeBend
        { -1.0f, 1.0f, 0.0f, false }, // midi.velCurve
        { 0.0f, 1.0f, 0.0f, false }, // midi.zone
        { -48.0f, 6.0f, 0.0f, false }, // mix.e1
        { 0.0f, 1.0f, 1.0f, false }, // mix.e1.on
        { -48.0f, 6.0f, -6.0f, false }, // mix.e2
        { 0.0f, 1.0f, 1.0f, false }, // mix.e2.on
        { -48.0f, 6.0f, -12.0f, false }, // mix.e3
        { 0.0f, 1.0f, 1.0f, false }, // mix.e3.on
        { -48.0f, 6.0f, -12.0f, false }, // mix.e4
        { 0.0f, 1.0f, 1.0f, false }, // mix.e4.on
        { 0.0f, 1.0f, 0.3f, false }, // mix.pan
        { -48.0f, 6.0f, 0.0f, false }, // mix.rhy
        { -1.0f, 1.0f, 0.35f, false }, // mm.0.amt
        { 0.0f, 29.0f, 5.0f, false }, // mm.0.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.0.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.0.pol
        { 0.0f, 28.0f, 1.0f, false }, // mm.0.src
        { -1.0f, 1.0f, 0.5f, false }, // mm.1.amt
        { 0.0f, 29.0f, 17.0f, false }, // mm.1.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.1.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.1.pol
        { 0.0f, 28.0f, 13.0f, false }, // mm.1.src
        { -1.0f, 1.0f, 0.0f, false }, // mm.10.amt
        { 0.0f, 29.0f, 0.0f, false }, // mm.10.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.10.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.10.pol
        { 0.0f, 28.0f, 0.0f, false }, // mm.10.src
        { -1.0f, 1.0f, 0.0f, false }, // mm.11.amt
        { 0.0f, 29.0f, 0.0f, false }, // mm.11.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.11.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.11.pol
        { 0.0f, 28.0f, 0.0f, false }, // mm.11.src
        { -1.0f, 1.0f, 0.0f, false }, // mm.12.amt
        { 0.0f, 29.0f, 0.0f, false }, // mm.12.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.12.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.12.pol
        { 0.0f, 28.0f, 0.0f, false }, // mm.12.src
        { -1.0f, 1.0f, 0.0f, false }, // mm.13.amt
        { 0.0f, 29.0f, 0.0f, false }, // mm.13.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.13.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.13.pol
        { 0.0f, 28.0f, 0.0f, false }, // mm.13.src
        { -1.0f, 1.0f, 0.0f, false }, // mm.14.amt
        { 0.0f, 29.0f, 0.0f, false }, // mm.14.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.14.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.14.pol
        { 0.0f, 28.0f, 0.0f, false }, // mm.14.src
        { -1.0f, 1.0f, 0.0f, false }, // mm.15.amt
        { 0.0f, 29.0f, 0.0f, false }, // mm.15.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.15.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.15.pol
        { 0.0f, 28.0f, 0.0f, false }, // mm.15.src
        { -1.0f, 1.0f, 0.0f, false }, // mm.16.amt
        { 0.0f, 29.0f, 0.0f, false }, // mm.16.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.16.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.16.pol
        { 0.0f, 28.0f, 0.0f, false }, // mm.16.src
        { -1.0f, 1.0f, 0.0f, false }, // mm.17.amt
        { 0.0f, 29.0f, 0.0f, false }, // mm.17.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.17.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.17.pol
        { 0.0f, 28.0f, 0.0f, false }, // mm.17.src
        { -1.0f, 1.0f, 0.0f, false }, // mm.18.amt
        { 0.0f, 29.0f, 0.0f, false }, // mm.18.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.18.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.18.pol
        { 0.0f, 28.0f, 0.0f, false }, // mm.18.src
        { -1.0f, 1.0f, 0.0f, false }, // mm.19.amt
        { 0.0f, 29.0f, 0.0f, false }, // mm.19.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.19.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.19.pol
        { 0.0f, 28.0f, 0.0f, false }, // mm.19.src
        { -1.0f, 1.0f, -0.25f, false }, // mm.2.amt
        { 0.0f, 29.0f, 12.0f, false }, // mm.2.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.2.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.2.pol
        { 0.0f, 28.0f, 24.0f, false }, // mm.2.src
        { -1.0f, 1.0f, 0.0f, false }, // mm.20.amt
        { 0.0f, 29.0f, 0.0f, false }, // mm.20.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.20.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.20.pol
        { 0.0f, 28.0f, 0.0f, false }, // mm.20.src
        { -1.0f, 1.0f, 0.0f, false }, // mm.21.amt
        { 0.0f, 29.0f, 0.0f, false }, // mm.21.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.21.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.21.pol
        { 0.0f, 28.0f, 0.0f, false }, // mm.21.src
        { -1.0f, 1.0f, 0.0f, false }, // mm.22.amt
        { 0.0f, 29.0f, 0.0f, false }, // mm.22.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.22.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.22.pol
        { 0.0f, 28.0f, 0.0f, false }, // mm.22.src
        { -1.0f, 1.0f, 0.0f, false }, // mm.23.amt
        { 0.0f, 29.0f, 0.0f, false }, // mm.23.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.23.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.23.pol
        { 0.0f, 28.0f, 0.0f, false }, // mm.23.src
        { -1.0f, 1.0f, 0.6f, false }, // mm.3.amt
        { 0.0f, 29.0f, 8.0f, false }, // mm.3.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.3.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.3.pol
        { 0.0f, 28.0f, 17.0f, false }, // mm.3.src
        { -1.0f, 1.0f, 0.0f, false }, // mm.4.amt
        { 0.0f, 29.0f, 0.0f, false }, // mm.4.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.4.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.4.pol
        { 0.0f, 28.0f, 0.0f, false }, // mm.4.src
        { -1.0f, 1.0f, 0.0f, false }, // mm.5.amt
        { 0.0f, 29.0f, 0.0f, false }, // mm.5.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.5.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.5.pol
        { 0.0f, 28.0f, 0.0f, false }, // mm.5.src
        { -1.0f, 1.0f, 0.0f, false }, // mm.6.amt
        { 0.0f, 29.0f, 0.0f, false }, // mm.6.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.6.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.6.pol
        { 0.0f, 28.0f, 0.0f, false }, // mm.6.src
        { -1.0f, 1.0f, 0.0f, false }, // mm.7.amt
        { 0.0f, 29.0f, 0.0f, false }, // mm.7.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.7.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.7.pol
        { 0.0f, 28.0f, 0.0f, false }, // mm.7.src
        { -1.0f, 1.0f, 0.0f, false }, // mm.8.amt
        { 0.0f, 29.0f, 0.0f, false }, // mm.8.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.8.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.8.pol
        { 0.0f, 28.0f, 0.0f, false }, // mm.8.src
        { -1.0f, 1.0f, 0.0f, false }, // mm.9.amt
        { 0.0f, 29.0f, 0.0f, false }, // mm.9.dst
        { 0.0f, 1.0f, 1.0f, false }, // mm.9.on
        { 0.0f, 1.0f, 0.0f, false }, // mm.9.pol
        { 0.0f, 28.0f, 0.0f, false }, // mm.9.src
        { 0.0f, 99999.0f, 777.0f, false }, // mod.seed
        { 0.0f, 1.0f, 0.0f, false }, // mode.malfunction
        { -12.0f, 0.0f, -0.3f, false }, // out.ceiling
        { 0.0f, 1.0f, 1.0f, false }, // out.dc
        { 0.0f, 1.0f, 0.0f, false }, // out.dither
        { 0.0f, 1.0f, 1.0f, false }, // out.limit
        { 0.0f, 1.0f, 0.5f, false }, // out.width
        { 0.0f, 2.0f, 1.0f, false }, // perf.profile
        { 0.0f, 1.0f, 1.0f, false }, // power
        { 0.0f, 1.0f, 0.5f, false }, // prob.1
        { 0.0f, 1.0f, 0.25f, false }, // prob.2
        { -1.0f, 1.0f, 0.0f, false }, // rmod.chaos
        { -1.0f, 1.0f, 0.0f, false }, // rmod.corr
        { -1.0f, 1.0f, 0.0f, false }, // rmod.cut
        { -1.0f, 1.0f, 0.0f, false }, // rmod.fb
        { -1.0f, 1.0f, 0.0f, false }, // rmod.fx
        { -1.0f, 1.0f, 0.0f, false }, // rmod.grain
        { -1.0f, 1.0f, 0.0f, false }, // rmod.master
        { -1.0f, 1.0f, 0.0f, false }, // rmod.pitch
        { 0.01f, 40.0f, 1.0f, true }, // rnd.1.rate
        { 0.01f, 40.0f, 2.0f, true }, // rnd.2.rate
        { 0.01f, 40.0f, 3.0f, true }, // rnd.3.rate
        { 0.01f, 40.0f, 4.0f, true }, // rnd.4.rate
        { 0.0f, 1.0f, 1.0f, false }, // rt.buscorr
        { 0.0f, 1.0f, 1.0f, false }, // rt.e1gran
        { 0.0f, 2.0f, 0.0f, false }, // rt.fxMode
        { 0.0f, 1.0f, 0.8f, false }, // rt.ret
        { 0.0f, 1.0f, 1.0f, false }, // rt.rhyBus
        { 0.0f, 1.0f, 0.0f, false }, // rt.rhygran
        { 0.0f, 1.0f, 0.2f, false }, // rt.sendA
        { 0.0f, 1.0f, 0.0f, false }, // rt.sendB
        { 0.0f, 1.0f, 1.0f, false }, // safe.dc
        { 0.0f, 1.0f, 1.0f, false }, // safe.limit
        { 0.0f, 1.0f, 0.0f, false }, // safe.mute
        { 0.0f, 1.0f, 0.0f, false }, // seq.human
        { 0.0f, 2.0f, 0.0f, false }, // seq.length
        { 0.0f, 1.0f, 1.0f, false }, // seq.mute.0
        { 0.0f, 1.0f, 1.0f, false }, // seq.mute.1
        { 0.0f, 1.0f, 1.0f, false }, // seq.mute.2
        { 0.0f, 1.0f, 1.0f, false }, // seq.mute.3
        { 0.0f, 1.0f, 1.0f, false }, // seq.mute.4
        { 0.0f, 1.0f, 1.0f, false }, // seq.mute.5
        { 0.0f, 1.0f, 1.0f, false }, // seq.mute.6
        { 0.0f, 1.0f, 1.0f, false }, // seq.mute.7
        { 0.0f, 1.0f, 0.0f, false }, // seq.poly
        { 0.0f, 3.0f, 1.0f, false }, // seq.res
        { 0.0f, 1.0f, 0.0f, false }, // seq.run
        { 0.0f, 1.0f, 0.0f, false }, // seq.swing
        { 0.0f, 1.0f, 0.0f, false }, // state.auto
        { 0.0f, 4.0f, 0.0f, false }, // state.current
        { 0.0f, 1.0f, 0.6f, false }, // state.intensity
        { 5.0f, 20000.0f, 800.0f, true }, // state.time
        { 0.0f, 2.0f, 0.0f, false }, // trig.mode
        { 0.0f, 127.0f, 36.0f, false }, // trig.note
        { 0.0f, 1.0f, 1.0f, false }, // trig.quant
        { 0.0f, 4.0f, 0.0f, false }, // trig.target
        { 0.0f, 5000.0f, 0.0f, false }, // voice.glide
        { 0.0f, 1.0f, 0.0f, false }, // voice.legato
        { 0.0f, 2.0f, 0.0f, false }, // voice.mode
        { 1.0f, 48.0f, 2.0f, false }, // voice.pbRange
        { 1.0f, 32.0f, 16.0f, false }, // voice.poly
        { 0.0f, 1.0f, 1.0f, false }, // voice.steal
        { 0.0f, 1.0f, 1.0f, false }, // voice.sustain
        { 0.0f, 1.0f, 0.2f, false }, // voice.uDetune
        { 0.0f, 1.0f, 0.5f, false }, // voice.uSpread
        { 1.0f, 8.0f, 1.0f, false }, // voice.unison
};
} // namespace mf::dsp::pi
