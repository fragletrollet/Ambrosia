# The sound engine without any plugin code.
set(EURORACK "" CACHE PATH "Checkout of github.com/pichenettes/eurorack with the stmlib submodule")
file(GLOB MI ${EURORACK}/plaits/dsp/*.cc ${EURORACK}/plaits/dsp/*/*.cc)
set(TWICE ${MI})
# Changed here, see the files: one that could read in front of its list, and one that counted blocks of 12 samples only.
list(REMOVE_ITEM MI ${EURORACK}/plaits/dsp/voice.cc ${EURORACK}/plaits/dsp/engine/wavetable_engine.cc)
list(APPEND MI ${ROOT}/overlay/plaits/dsp/voice.cc ${ROOT}/overlay/plaits/dsp/engine/wavetable_engine.cc ${EURORACK}/plaits/resources.cc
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
add_library(xxl_dsp STATIC ${ROOT}/core/params.cc ${ROOT}/core/presets.cc ${ROOT}/core/morphs.cc ${ROOT}/core/preset_file.cc ${ROOT}/core/voice.cc ${ROOT}/core/wavetable.cc ${ROOT}/core/banks.cc ${ROOT}/core/reader.cc ${ROOT}/core/radio.cc ${ROOT}/core/piano.cc ${ROOT}/core/shoal.cc ${ROOT}/core/stations.cc ${ROOT}/core/recordings.cc ${ROOT}/core/flac.cc ${ROOT}/core/modulation.cc ${ROOT}/core/shapes.cc ${ROOT}/core/motion.cc ${ROOT}/core/curves.cc ${ROOT}/core/preview.cc ${ROOT}/core/engine.cc ${ROOT}/core/two_effects.cc ${ROOT}/core/frames.cc ${ROOT}/core/sequencer.cc ${ROOT}/core/pattern.cc ${ROOT}/core/chain.cc ${ROOT}/core/random_lines.cc ${ROOT}/core/gpl/drum_map.cc ${ROOT}/core/effects.cc ${ROOT}/core/rewind.cc ${ROOT}/core/space.cc ${ROOT}/core/lush.cc ${ROOT}/core/mist.cc ${ROOT}/core/silt.cc ${ROOT}/core/springs.cc ${ROOT}/core/worn.cc ${ROOT}/core/wreck.cc ${ROOT}/core/echo.cc ${ROOT}/core/body.cc ${ROOT}/core/crumple.cc ${ROOT}/core/bow.cc ${ROOT}/core/voice_filter.cc ${ROOT}/core/spectral_filter.cc
  ${ROOT}/core/resampler.cc ${ROOT}/model/analog.cc ${MI})
# The recordings of RADIO and PIANO go into the program as they are: the assembler reads the files.
# XXL_RECORDINGS_FILE: they stand in one file, recordings.bin, in Contents/Resources of the bundle. For the Mac, where the program is there twice.
option(XXL_RECORDINGS_FILE "Recordings in Contents/Resources/recordings.bin, not in the program" OFF)
file(GLOB FLAC ${ROOT}/core/recordings/*.flac)
list(SORT FLAC)
set(DATA ${CMAKE_BINARY_DIR}/recordings/recordings-data.inc)
set(LINES "")
set(i 0)
foreach(f ${FLAC})
  if(XXL_RECORDINGS_FILE)
    file(SIZE ${f} n)
    string(APPEND LINES "${n},\n")
  else()
    string(APPEND LINES "RECORDING(${i}, \"${f}\")\n")
  endif()
  math(EXPR i "${i}+1")
endforeach()
file(WRITE ${DATA}.new "${LINES}")
configure_file(${DATA}.new ${DATA} COPYONLY)      # only if something changed
if(XXL_RECORDINGS_FILE)
  set_source_files_properties(${ROOT}/core/recordings.cc PROPERTIES COMPILE_DEFINITIONS XXL_RECORDINGS_FILE)
  target_link_libraries(xxl_dsp PUBLIC ${CMAKE_DL_LIBS})
  set(BIN ${CMAKE_BINARY_DIR}/recordings.bin)
  add_custom_command(OUTPUT ${BIN} COMMAND ${CMAKE_COMMAND} -E cat ${FLAC} > ${BIN} DEPENDS ${FLAC} VERBATIM)
  add_custom_target(recordings_bin ALL DEPENDS ${BIN})
endif()
set_source_files_properties(${ROOT}/core/recordings.cc PROPERTIES INCLUDE_DIRECTORIES ${CMAKE_BINARY_DIR}/recordings OBJECT_DEPENDS "${DATA};${FLAC}")
# Plaits a second time, for 96 kHz, under the name plaits2. Six models need other numbers there: their files are in overlay/twice.
list(REMOVE_ITEM TWICE ${EURORACK}/plaits/dsp/voice.cc ${EURORACK}/plaits/dsp/engine/wavetable_engine.cc ${EURORACK}/plaits/dsp/engine/grain_engine.cc ${EURORACK}/plaits/dsp/engine/waveshaping_engine.cc
  ${EURORACK}/plaits/dsp/engine2/phase_distortion_engine.cc ${EURORACK}/plaits/dsp/engine2/wave_terrain_engine.cc ${EURORACK}/plaits/dsp/engine2/virtual_analog_vcf_engine.cc ${EURORACK}/plaits/dsp/engine2/string_machine_engine.cc)
foreach(f grain_engine waveshaping_engine phase_distortion_engine wave_terrain_engine virtual_analog_vcf_engine string_machine_engine)
  list(APPEND TWICE ${ROOT}/overlay/twice/${f}.cc)
endforeach()
add_library(xxl_twice OBJECT ${ROOT}/core/twice.cc ${ROOT}/overlay/plaits/dsp/voice.cc ${ROOT}/overlay/plaits/dsp/engine/wavetable_engine.cc ${EURORACK}/plaits/resources.cc ${TWICE})
target_include_directories(xxl_twice PRIVATE ${ROOT}/overlay/twice ${ROOT}/overlay ${ROOT} ${EURORACK})
target_compile_definitions(xxl_twice PRIVATE plaits=plaits2 OS=2 TEST _USE_MATH_DEFINES)
target_sources(xxl_dsp PRIVATE $<TARGET_OBJECTS:xxl_twice>)
foreach(t xxl_dsp xxl_twice)
  target_compile_options(${t} PRIVATE -O2 -ffast-math -w)
  if(NOT APPLE AND CMAKE_SYSTEM_PROCESSOR MATCHES "x86|AMD64|i.86")
    target_compile_options(${t} PRIVATE -msse2)
  endif()
  if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")      # see core/zeroed.h: the zeros count, also where a constructor sets nothing
    target_compile_options(${t} PRIVATE -fno-lifetime-dse)
  endif()
  if(MINGW)      # The effects store 12-bit samples in 3 bytes. Windows' own rules make that 4, and the memory too small.
    target_compile_options(${t} PUBLIC -mno-ms-bitfields)
  endif()
  set_target_properties(${t} PROPERTIES POSITION_INDEPENDENT_CODE ON)
endforeach()
# Sixty modes for every voice: worth making four at a time. The rest must stay as it is, or old songs change in the last bit.
set_source_files_properties(${ROOT}/core/body.cc ${ROOT}/core/bow.cc ${ROOT}/core/voice_filter.cc ${ROOT}/core/spectral_filter.cc ${ROOT}/core/reader.cc PROPERTIES COMPILE_OPTIONS -O3)
target_include_directories(xxl_dsp PUBLIC ${ROOT}/overlay ${ROOT} ${EURORACK})
target_compile_definitions(xxl_dsp PUBLIC TEST _USE_MATH_DEFINES)
