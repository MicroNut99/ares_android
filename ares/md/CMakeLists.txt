ares_components(
  m68000
  z80
  sh2
  ssp1601
  sn76489
  ym2612
  m24c
)

target_link_libraries(ares PRIVATE qon)

ares_add_sources(
  CORE #
    md
  UNITY #
    md.cpp
  PRIMARY #
    bus/bus.cpp
    cpu/cpu.cpp
    apu/apu.cpp
    vdp/vdp.cpp
    opn2/opn2.cpp
    m32x/m32x.cpp
    mcd/mcd.cpp
    system/system.cpp
    cartridge/cartridge.cpp
    controller/controller.cpp
)

ares_add_sources(
  CORE #
    md
  INCLUDED #
    md.hpp
    CMakeLists.txt
)

ares_add_sources(
  CORE #
    md
  INCLUDED #
    apu/apu.hpp
    apu/bus.cpp
    apu/debugger.cpp
    apu/serialization.cpp
)

ares_add_sources(
  CORE #
    md
  INCLUDED #
    bus/bus.hpp
    bus/inline.hpp
    bus/serialization.cpp
)

ares_add_sources(
  CORE #
    md
  INCLUDED #
    cartridge/cartridge.hpp
    cartridge/serialization.cpp
    cartridge/slot.cpp
    cartridge/slot.hpp
)

ares_add_sources(
  CORE #
    md
  INCLUDED #
    cartridge/board/banked.cpp
    cartridge/board/board.cpp
    cartridge/board/board.hpp
    cartridge/board/debugger.cpp
    cartridge/board/game-genie.cpp
    cartridge/board/j-cart.cpp
    cartridge/board/linear.cpp
    cartridge/board/mega-32x.cpp
    cartridge/board/everdrive-pro.cpp
    cartridge/board/ram-cart.cpp
    cartridge/board/realtec.cpp
    cartridge/board/standard.cpp
    cartridge/board/svp.cpp
)

ares_add_sources(
  CORE #
    md
  INCLUDED #
    controller/controller.hpp
    controller/port.cpp
    controller/port.hpp
)

ares_add_sources(
  CORE #
    md
  INCLUDED #
    controller/control-pad/control-pad.cpp
    controller/control-pad/control-pad.hpp
)

ares_add_sources(
  CORE #
    md
  INCLUDED #
    controller/fighting-pad/fighting-pad.cpp
    controller/fighting-pad/fighting-pad.hpp
)

ares_add_sources(
  CORE #
    md
  INCLUDED #
    controller/mega-mouse/mega-mouse.cpp
    controller/mega-mouse/mega-mouse.hpp
)

ares_add_sources(
  CORE #
    md
  INCLUDED #
    cpu/bus.cpp
    cpu/cpu.hpp
    cpu/debugger.cpp
    cpu/io.cpp
    cpu/serialization.cpp
)

ares_add_sources(
  CORE #
    md
  INCLUDED #
    m32x/bus-external.cpp
    m32x/bus-internal.cpp
    m32x/debugger.cpp
    m32x/io-external.cpp
    m32x/io-internal.cpp
    m32x/m32x.hpp
    m32x/pwm.cpp
    m32x/serialization.cpp
    m32x/sh7604.cpp
    m32x/vdp.cpp
)

ares_add_sources(
  CORE #
    md
  INCLUDED #
    mcd/bus-external.cpp
    mcd/bus-internal.cpp
    mcd/cdc-transfer.cpp
    mcd/cdc.cpp
    mcd/cdd-dac.cpp
    mcd/cdd.cpp
    mcd/megald.cpp
    mcd/debugger.cpp
    mcd/gpu.cpp
    mcd/io-external.cpp
    mcd/io-internal.cpp
    mcd/irq.cpp
    mcd/mcd.hpp
    mcd/pcm.cpp
    mcd/serialization.cpp
    mcd/timer.cpp
)

ares_add_sources(
  CORE #
    md
  INCLUDED #
    opn2/opn2.hpp
    opn2/serialization.cpp
)

ares_add_sources(
  CORE #
    md
  INCLUDED #
    system/controls.cpp
    system/serialization.cpp
    system/system.hpp
)

ares_add_sources(
  CORE #
    md
  INCLUDED #
    vdp/color.cpp
    vdp/dac.cpp
    vdp/debugger.cpp
    vdp/dma.cpp
    vdp/fifo.cpp
    vdp/io.cpp
    vdp/irq.cpp
    vdp/layer.cpp
    vdp/layers.cpp
    vdp/main.cpp
    vdp/memory.cpp
    vdp/prefetch.cpp
    vdp/psg.cpp
    vdp/serialization.cpp
    vdp/sprite.cpp
    vdp/vdp.hpp
    vdp/window.cpp
)

ares_add_sources(
  CORE #
    md
  INCLUDED #
    vdp-performance/background.cpp
    vdp-performance/color.cpp
    vdp-performance/debugger.cpp
    vdp-performance/dma.cpp
    vdp-performance/io.cpp
    vdp-performance/irq.cpp
    vdp-performance/main.cpp
    vdp-performance/memory.cpp
    vdp-performance/object.cpp
    vdp-performance/psg.cpp
    vdp-performance/render.cpp
    vdp-performance/serialization.cpp
    vdp-performance/sprite.cpp
    vdp-performance/vdp.cpp
    vdp-performance/vdp.hpp
)

# DraculaX CD32X (docs/101): the Mega EverDrive PRO's 'dracx' model - the PC Engine CD machine (the cart's FPGA
# engine's C models, checked against Mednafen), C sources compiled as C++, each on its own (their static helpers share
# names), with the interpreter's per-instruction hook (TRACECHECK) that the machine's timing runs in.
set(_dracx ${CMAKE_CURRENT_SOURCE_DIR}/cartridge/board/dracx)
set(_dracx_src ${_dracx}/dxm.c ${_dracx}/huc_rt.c ${_dracx}/interp.c ${_dracx}/vdc_model.c ${_dracx}/vdc_timing.c
    ${_dracx}/io_model.c ${_dracx}/scsi_model.c)
target_sources(ares PRIVATE ${_dracx_src})
set_source_files_properties(${_dracx_src} TARGET_DIRECTORY ares PROPERTIES LANGUAGE CXX
    COMPILE_DEFINITIONS TRACECHECK SKIP_UNITY_BUILD_INCLUSION ON)

# CD32X cart compositor (CD32X-BootCamp cartfx/, fpga-cartfx branch): the 'cartfx-hur' / 'cartfx-oj' / 'cartfx-stx'
# configurations' reference model (model/cartfx.c, the C the engine was checked against in Verilator), compiled as C++
set(_cartfx_src ${CMAKE_CURRENT_SOURCE_DIR}/cartridge/board/cartfx/cartfx.c)
target_sources(ares PRIVATE ${_cartfx_src})
# (no precompiled ares.hpp for it: the model has its own s13(), ares/types.hpp a type of that name - the Windows build)
set_source_files_properties(${_cartfx_src} TARGET_DIRECTORY ares PROPERTIES LANGUAGE CXX SKIP_UNITY_BUILD_INCLUSION ON
    SKIP_PRECOMPILE_HEADERS ON)

# DevilutionCD32X FX (MicroNut99/DevilutionCD32X): the 'dvfx' configuration's model (board/dvfx/fxm, the game's own,
# copied unchanged: board/dvfx/SOURCE.md5), no precompiled header (as cartfx.c)
set(_dvfx_src ${CMAKE_CURRENT_SOURCE_DIR}/cartridge/board/dvfx/fxm_ares.cpp)
target_sources(ares PRIVATE ${_dvfx_src})
set_source_files_properties(${_dvfx_src} TARGET_DIRECTORY ares PROPERTIES SKIP_UNITY_BUILD_INCLUSION ON
    SKIP_PRECOMPILE_HEADERS ON)

# Tomba CD32X's engine (MicroNut99/Tomba_CD32X fpga/): the 'tomba' configuration's model (board/tomba/tomba.c, bit for bit
# what tomba_core.sv does in Tomba's tb_core.cpp SHADOW=1), compiled as C++, no precompiled header (as cartfx.c)
# (build 12, 'tomba12': + the PS1's CPU, board/tomba/tmips.c)
set(_tomba_src ${CMAKE_CURRENT_SOURCE_DIR}/cartridge/board/tomba/tomba.c ${CMAKE_CURRENT_SOURCE_DIR}/cartridge/board/tomba/tmips.c)
target_sources(ares PRIVATE ${_tomba_src})
set_source_files_properties(${_tomba_src} TARGET_DIRECTORY ares PROPERTIES LANGUAGE CXX SKIP_UNITY_BUILD_INCLUSION ON
    SKIP_PRECOMPILE_HEADERS ON)

# Gate of Thunder CD32X (docs/37): the Mega EverDrive PRO's 'gotx' model - the same machine with GoT's timer
# (tools/m2host/gotm.c), each file through a wrapper that puts it in namespace gotx (its models share dracx's names)
set(_gotx ${CMAKE_CURRENT_SOURCE_DIR}/cartridge/board/gotx)
set(_gotx_src ${_gotx}/gx_gotm.cpp ${_gotx}/gx_huc_rt.cpp ${_gotx}/gx_interp.cpp ${_gotx}/gx_vdc_model.cpp ${_gotx}/gx_vdc_timing.cpp
    ${_gotx}/gx_io_model.cpp ${_gotx}/gx_scsi_model.cpp)
target_sources(ares PRIVATE ${_gotx_src})
set_source_files_properties(${_gotx_src} TARGET_DIRECTORY ares PROPERTIES
    COMPILE_DEFINITIONS TRACECHECK SKIP_UNITY_BUILD_INCLUSION ON)

# Sapphire CD32X (docs/66): the Mega EverDrive PRO's 'sapx' model - the machine with the Arcade Card (tools/m2host/sapm.c),
# each file through a wrapper that puts it in namespace sapx (its models share dracx's and gotx's names)
set(_sapx ${CMAKE_CURRENT_SOURCE_DIR}/cartridge/board/sapx)
set(_sapx_src ${_sapx}/sx_sapm.cpp ${_sapx}/sx_huc_rt.cpp ${_sapx}/sx_interp.cpp ${_sapx}/sx_vdc_model.cpp ${_sapx}/sx_vdc_timing.cpp
    ${_sapx}/sx_io_model.cpp ${_sapx}/sx_scsi_model.cpp ${_sapx}/sx_ac_model.cpp)
target_sources(ares PRIVATE ${_sapx_src})
set_source_files_properties(${_sapx_src} TARGET_DIRECTORY ares PROPERTIES
    COMPILE_DEFINITIONS TRACECHECK SKIP_UNITY_BUILD_INCLUSION ON)
# Super Hang-On CD32X FX: the 'shfx' model - the arcade's main 68000 and video (the repo's host/shangon_ref.cpp as a
# library, tools/ares/sync_model.sh) with Musashi (MIT) for its 68000
set(_shfx ${CMAKE_CURRENT_SOURCE_DIR}/cartridge/board/shfx)
set(_shfx_c ${_shfx}/musashi/m68kcpu.c ${_shfx}/musashi/m68kops.c ${_shfx}/musashi/m68kdasm.c ${_shfx}/musashi/softfloat/softfloat.c ${_shfx}/z80/z80.c ${_shfx}/snd.c)
set(_shfx_cpp ${_shfx}/sh_board.cpp ${_shfx}/sh_sound.cpp)
target_sources(ares PRIVATE ${_shfx_c} ${_shfx_cpp})
set_source_files_properties(${_shfx_c} TARGET_DIRECTORY ares PROPERTIES LANGUAGE C
    COMPILE_DEFINITIONS "MUSASHI_CNF=\"shconf.h\"" INCLUDE_DIRECTORIES "${_shfx};${_shfx}/musashi;${_shfx}/z80"
    SKIP_UNITY_BUILD_INCLUSION ON SKIP_PRECOMPILE_HEADERS ON)
set_source_files_properties(${_shfx_cpp} TARGET_DIRECTORY ares PROPERTIES
    COMPILE_DEFINITIONS "SHB_LIBRARY;MUSASHI_CNF=\"shconf.h\"" INCLUDE_DIRECTORIES "${_shfx};${_shfx}/musashi;${_shfx}/z80"
    SKIP_UNITY_BUILD_INCLUSION ON SKIP_PRECOMPILE_HEADERS ON)

