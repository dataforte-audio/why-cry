# Why Cry? - switchless inductor wah
#
# Built with DPF: one codebase -> LV2 (+ modgui), VST3, CLAP and a JACK
# standalone app.  The DSP is the faust-generated IIR in src/; the circuit
# model is generated into plugins/WhyCry/WahCoeffs.hpp by tools/gen_tf.py.
#
# Targets:
#   make               build all formats into bin/
#   make NOUI=true     DSP only (build hosts without cairo/X11)
#   make FORMATS=vst3  only the listed formats, colon-separated (used by the
#                      CI releases: FORMATS=lv2_sep:vst3:clap / vst3 / au)
#   make install       install the LV2 bundle into $(INSTALL_DIR)
#   make install-all   also VST3 and CLAP into $(VST3_DIR) / $(CLAP_DIR)
#   make test          LV2 C-API test harness (DSP + MIDI behaviour)
#   make test-ui       drive the real UI under Xvfb (needs xvfb-run, XTest)
#   make test-modgui   check the modgui in headless Chrome (needs PIL)
#   make test-clap     CLAP load/process smoke test
#   make test-all      all of the above
#   make dsp           regenerate src/whycry.cc from the .dsp
#   make tf            regenerate plugins/WhyCry/WahCoeffs.hpp (needs sympy)
#   make brand         regenerate plugins/WhyCry/BrandPath.hpp (needs fontTools)
#   make presets       regenerate plugins/WhyCry/Presets.hpp from presets/*.json
#   make screenshot    re-render screenshot.png (README image) from the artwork
#   make modgui        re-render the modgui images from the artwork
#   make clean

PLUG    := whycry
BUNDLE  := bin/$(PLUG).lv2
DSP     := src/$(PLUG).dsp
CC_GEN  := src/$(PLUG).cc

PREFIX      ?= /usr
INSTALL_DIR ?= $(PREFIX)/lib/lv2
VST3_DIR    ?= $(PREFIX)/lib/vst3
CLAP_DIR    ?= $(PREFIX)/lib/clap
BIN_DIR     ?= $(PREFIX)/bin

# Formats built into bin/ (passed to the plugin makefile). The default
# builds everything locally; the release workflow overrides it per
# platform with a colon-separated list, so the value needs no shell
# quoting: FORMATS=lv2_sep:vst3:clap (Linux), FORMATS=vst3 (Windows),
# FORMATS=au (macOS).
TARGETS ?= lv2_sep vst3 clap jack
ifneq ($(FORMATS),)
TARGETS := $(subst :, ,$(FORMATS))
endif
WITH_LV2 := $(if $(filter lv2 lv2_sep,$(TARGETS)),true,false)

# Path to the guitarix dsp2cc tool (used by 'make dsp' only; the
# checked-in generated C++ builds without it).
DSP2CC  ?= /home/tst/Fun/guitarix/trunk/tools/dsp2cc

TTL_GEN := dpf/utils/lv2_ttl_generator

.PHONY: screenshot all plugin ttl dsp tf brand presets modgui install install-all test test-clap test-ui test-modgui test-modgui-js test-all cpu clean distclean

all: ttl

# queried by the CI action before building
features:
	@echo "features: LV2 (DSP+UI+modgui), VST3, CLAP, JACK standalone"

dpf/Makefile.plugins.mk:
	git submodule update --init --recursive

$(TTL_GEN): dpf/Makefile.plugins.mk
	$(MAKE) -C dpf/utils/lv2-ttl-generator

plugin: dpf/Makefile.plugins.mk
	$(MAKE) -C plugins/WhyCry NOUI=$(NOUI) TARGETS="$(TARGETS)"

ifeq ($(WITH_LV2),true)
# generate the LV2 TTL (incl. presets.ttl from the plugin programs) and
# add the static modgui
ttl: plugin $(TTL_GEN)
	EXE_WRAPPER="$(EXE_WRAPPER)" dpf/utils/generate-ttl.sh bin
	# DPF prefixes audio port symbols with "lv2_"; restore the plugin's
	# original "in"/"out" (pedalboards store connections by symbol)
	# -i.bak works with both GNU sed (Linux) and BSD sed (macOS)
	sed -i.bak -e 's/lv2:symbol "lv2_in"/lv2:symbol "in"/' \
	           -e 's/lv2:symbol "lv2_out"/lv2:symbol "out"/' $(BUNDLE)/$(PLUG)_dsp.ttl
	rm -f $(BUNDLE)/$(PLUG)_dsp.ttl.bak
	rm -rf $(BUNDLE)/modgui
	cp -r modgui $(BUNDLE)/modgui
	mv $(BUNDLE)/modgui/modgui.ttl $(BUNDLE)/modgui.ttl
else
ttl: plugin
	@echo "TARGETS=$(TARGETS): no LV2 bundle, skipping the TTL/modgui step"
endif

dsp:
	python3 $(DSP2CC) --init-type=plugin-lv2 -double -o $(CC_GEN) $(DSP)

tf:
	python3 tools/gen_tf.py > plugins/WhyCry/WahCoeffs.hpp

brand:
	python3 tools/gen_brand.py

presets:
	python3 tools/gen_presets.py presets/whycry.json plugins/WhyCry/Presets.hpp

build/render_modgui: tools/render_modgui.cpp plugins/WhyCry/Artwork.hpp plugins/WhyCry/BrandPath.hpp
	mkdir -p build
	$(CXX) -O2 -std=c++17 -Wall -o $@ $< $$(pkg-config --cflags --libs cairo)

modgui: build/render_modgui
	build/render_modgui modgui

# README image: the pedal at its default settings, 1.5x the design size
screenshot: build/render_modgui
	build/render_modgui --preview screenshot.png 1.5

install: ttl
	mkdir -p "$(DESTDIR)$(INSTALL_DIR)"
	rm -rf "$(DESTDIR)$(INSTALL_DIR)/$(PLUG).lv2"
	cp -r $(BUNDLE) "$(DESTDIR)$(INSTALL_DIR)/"

install-all: install
	mkdir -p "$(DESTDIR)$(VST3_DIR)" "$(DESTDIR)$(CLAP_DIR)" "$(DESTDIR)$(BIN_DIR)"
	rm -rf "$(DESTDIR)$(VST3_DIR)/$(PLUG).vst3"
	cp -r bin/$(PLUG).vst3 "$(DESTDIR)$(VST3_DIR)/"
	cp bin/$(PLUG).clap "$(DESTDIR)$(CLAP_DIR)/"
	cp bin/$(PLUG) "$(DESTDIR)$(BIN_DIR)/$(PLUG)"

test: ttl
	$(CC) -O2 -o build/wc_test tests/wc_test.c -ldl -lm
	build/wc_test $(CURDIR)/$(BUNDLE)/$(PLUG)_dsp.so

# Drives the real UI under Xvfb with XTest: host->UI values, knob drags,
# wheel, double-click reset, selector clicks, treadle drag, bypass.
# Ports: wah 2, model 3, q 4, range 5, level 6, mix 7, midi_cc 8,
# midi_sw 9, midi_mode 10, release 11, heel 12, lv2_enabled 13.
UI_SHOTS ?= build/ui-shots
test-ui: ttl
	mkdir -p build $(UI_SHOTS)
	$(CC) -O2 -o build/ui_test tests/ui_test.c -ldl -lm -lX11 -lXtst
	xvfb-run -a -s "-screen 0 1400x1400x24" build/ui_test \
	  $(CURDIR)/$(BUNDLE)/$(PLUG)_ui.so http://dataforte.net/plugins/$(PLUG) \
	  $(CURDIR)/$(BUNDLE)/ 320x825 portmap:lv2_enabled=14 \
	  size:320x825 shot:$(UI_SHOTS)/default.png \
	  set:3=5 set:4=0 set:5=5 set:6=2 set:7=5 set:8=10 set:14=0 \
	  shot:$(UI_SHOTS)/host-values.png \
	  drag:160,281,-80 expect:3\>7 \
	  wheel:75,720,5 expect:5\>5 \
	  drag:75,720,-60 expect:5\>7 dclick:75,720 expect:5=10 \
	  click:75,620 expect:4=1 \
	  click:245,620 expect:6=3 \
	  resize:640x1650 size:640x1650 shot:$(UI_SHOTS)/640x1650.png \
	  resize:500x300 shot:$(UI_SHOTS)/500x300-letterbox.png \
	  program:0,1 shot:$(UI_SHOTS)/preset.png

# CLAP: load through the factory, activate, process, list parameters
test-clap: ttl
	mkdir -p build
	$(CC) -O2 -std=c11 -Idpf/distrho/src -o build/clap_check tests/clap_check.c -ldl -lm
	build/clap_check bin/$(PLUG).clap net.dataforte.$(PLUG) 12

test-all: test test-clap test-ui test-modgui test-modgui-js

cpu: ttl
	$(CC) -O2 -o build/wc_cpu tests/wc_cpu.c -ldl -lm
	build/wc_cpu $(CURDIR)/$(BUNDLE)/$(PLUG)_dsp.so

# Functional check of the modgui:javascript treadle driver (headless Chrome).
test-modgui-js:
	mkdir -p build
	python3 tests/modgui_js_check.py modgui build

# Renders the modgui in headless Chrome at the default values and checks
# every control against the cairo artwork (needs google-chrome + PIL).
test-modgui: build/render_modgui modgui ttl
	python3 tests/modgui_ports_check.py $(BUNDLE)/$(PLUG)_dsp.ttl modgui/icon.html
	build/render_modgui --preview build/modgui-ref.png 1.6 5.0 0 10.0 2.0 5.0 10.0 11 64 0 400 0.5 0 > /dev/null
	python3 tests/modgui_check.py modgui build build/modgui-ref.png \
	  wah=5.0:0:10 model=0:0:5 q=10:0:10 range=2:0:5 level=5:0:10 mix=10:0:10 \
	  led=on

clean:
	$(MAKE) -C plugins/WhyCry clean
	rm -rf bin build

distclean: clean
	$(MAKE) -C dpf clean

# --- website fragment -------------------------------------------------------
# site/ holds the page data (plugin.json, body.md) plus a hero render and one
# image per preset, generated from the artwork. `make site-check` compares a
# digest of the inputs with site/.render-stamp, so a fragment that no longer
# matches its artwork fails CI without needing a renderer.
site: build/render_modgui
	python3 tools/gen_site.py

site-check:
	python3 tools/gen_site.py --check

.PHONY: site site-check
