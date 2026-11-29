KICAD := ./scripts/kicad.sh
BOARD := pico_btkm_selector.kicad_pcb
SCH := pico_btkm_selector.kicad_sch
NET := pico_btkm_selector.net

.PHONY: all sch pcb route placement silk-check erc drc netlist check toolchain-check qr qr-check fab-check gerbers render print-layout clean

all: check gerbers

sch:
	./scripts/gen_sch.sh

pcb:
	$(KICAD) python3 scripts/gen_pcb.py

route: pcb
	$(KICAD) python3 scripts/route_pcb.py

placement:
	$(KICAD) python3 scripts/check_placement.py

silk-check:
	$(KICAD) python3 scripts/check_silk.py

netlist:
	$(KICAD) kicad-cli sch export netlist $(SCH) -o $(NET)

erc:
	$(KICAD) kicad-cli sch erc $(SCH) -o erc.rpt \
		--severity-error --exit-code-violations

drc: route
	$(KICAD) kicad-cli pcb drc $(BOARD) -o drc.rpt \
		--severity-error --schematic-parity --exit-code-violations

toolchain-check:
	python3 scripts/check_toolchain.py

qr:
	./scripts/gen_qr.sh

qr-check:
	python3 scripts/check_qr.py

check: toolchain-check qr-check pcb placement silk-check drc erc

gerbers: route
	mkdir -p gerbers
	rm -rf gerbers
	mkdir -p gerbers
	$(KICAD) kicad-cli pcb export gerbers -o gerbers/ \
		--layers F.Cu,B.Cu,F.Silkscreen,B.Silkscreen,F.Mask,B.Mask,Edge.Cuts \
		$(BOARD)
	$(KICAD) kicad-cli pcb export drill -o gerbers/ --excellon-separate-th $(BOARD)
	rm -f pico_btkm_selector-gerbers.zip
	$(KICAD) sh -c 'cd gerbers && zip -q ../pico_btkm_selector-gerbers.zip ./*'
	python3 scripts/check_fab.py

fab-check:
	python3 scripts/check_fab.py

print-layout:
	$(KICAD) python3 scripts/gen_print_layout.py
	$(KICAD) kicad-cli pcb export pdf $(abspath $(CURDIR)/../../.tmp/print-layout.kicad_pcb) \
		-o pico_btkm_selector-1to1-a4.pdf \
		--layers F.Silkscreen,F.Fab,Edge.Cuts,Dwgs.User \
		--sketch-pads-on-fab-layers --mode-single --black-and-white

render:
	$(KICAD) kicad-cli pcb render $(BOARD) -o render-top.png \
		--side top --width 2000 --height 2000 --quality high --floor
	$(KICAD) kicad-cli pcb render $(BOARD) -o render-bottom.png \
		--side bottom --width 2000 --height 2000 --quality high --floor

clean:
	rm -rf gerbers pico_btkm_selector-gerbers.zip
	rm -f erc.rpt drc.rpt drc_parity.rpt $(NET) render-top.png render-bottom.png
