# The sound engine without any plugin code.
set(EURORACK "" CACHE PATH "Checkout of github.com/pichenettes/eurorack with the stmlib submodule")
file(GLOB MI ${EURORACK}/plaits/dsp/*.cc ${EURORACK}/plaits/dsp/*/*.cc)
list(APPEND MI ${EURORACK}/plaits/resources.cc
  ${EURORACK}/tides2/poly_slope_generator.cc ${EURORACK}/tides2/resources.cc ${EURORACK}/tides2/ramp/ramp_extractor.cc
  ${EURORACK}/stages/segment_generator.cc ${EURORACK}/stages/resources.cc
  ${EURORACK}/beads/dsp/processor.cc ${EURORACK}/beads/dsp/mu_law.cc ${EURORACK}/beads/dsp/delay_clock.cc
  ${ROOT}/overlay/beads/dsp/delay_controller.cc ${EURORACK}/beads/dsp/trigger_generator.cc ${EURORACK}/beads/resources.cc
  ${EURORACK}/stmlib/utils/random.cc ${EURORACK}/stmlib/dsp/units.cc ${EURORACK}/stmlib/dsp/atan.cc)
foreach(f resources random/t_generator random/x_y_generator random/output_channel random/quantizer random/lag_processor ramp/ramp_extractor)
  list(APPEND MI ${EURORACK}/marbles/${f}.cc)
endforeach()
foreach(f processor envelope vactrol follower compressor lorenz_generator svf resources)
  list(APPEND MI ${EURORACK}/streams/${f}.cc)
endforeach()
add_library(xxl_dsp STATIC ${ROOT}/core/params.cc ${ROOT}/core/presets.cc ${ROOT}/core/preset_file.cc ${ROOT}/core/voice.cc ${ROOT}/core/modulation.cc ${ROOT}/core/curves.cc ${ROOT}/core/preview.cc ${ROOT}/core/engine.cc ${ROOT}/core/sequencer.cc ${ROOT}/core/pattern.cc ${ROOT}/core/chain.cc ${ROOT}/core/random_lines.cc ${ROOT}/core/gpl/drum_map.cc ${ROOT}/core/effects.cc
  ${ROOT}/core/resampler.cc ${ROOT}/model/analog.cc ${MI})
target_include_directories(xxl_dsp PUBLIC ${ROOT}/overlay ${ROOT} ${EURORACK})
target_compile_definitions(xxl_dsp PUBLIC TEST _USE_MATH_DEFINES)
target_compile_options(xxl_dsp PRIVATE -O2 -ffast-math -w)
if(NOT APPLE AND CMAKE_SYSTEM_PROCESSOR MATCHES "x86|AMD64|i.86")
  target_compile_options(xxl_dsp PRIVATE -msse2)
endif()
set_target_properties(xxl_dsp PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")      # see core/zeroed.h: the zeros count, also where a constructor sets nothing
  target_compile_options(xxl_dsp PRIVATE -fno-lifetime-dse)
endif()
if(MINGW)      # The effects store 12-bit samples in 3 bytes. Windows' own rules make that 4, and the memory too small.
  target_compile_options(xxl_dsp PUBLIC -mno-ms-bitfields)
endif()
