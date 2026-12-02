# ДЗ2. Гонки и накопление на сетке.
# Цели: all test tsan bench plots hunt-tsan clean
THREADS ?= 1,2,4,8,16
include ../common.mk

# ===== УКАЖИТЕ СВОЙ ВАРИАНТ И ЧИСЛО ЯДЕР =====
V    ?= 4
TMAX ?= 8          # число потоков для опыта с распределениями (= число физических ядер)
# =============================================

SIGMA_THREADS := $(strip $(TMAX))
ifneq ($(SIGMA_THREADS),16)
SIGMA_THREADS := $(SIGMA_THREADS),16
endif

NTEST ?= 200000
NBENCH ?= 5000000
HUNT := $(patsubst src/%.c,%,$(wildcard src/hunt*.c))
FIX  := $(patsubst src/%.c,%,$(wildcard src/fix*.c))     # ваши исправления фрагментов

all: build/cic$(EXE) $(foreach h,$(HUNT) $(FIX),build/$(h)$(EXE))

# gcc размещает приватные копии reduction(+:rho[:ng]) на стеке потока.
# Для больших сеток поднимаем лимиты (почему — вопрос защиты).
BIGSTACK = ulimit -s 1048576 2>/dev/null || ulimit -s unlimited 2>/dev/null || true; export OMP_STACKSIZE=512M;

# Корректность: все обязательные стратегии против seq, ваш вариант + 1D и 2D контроль
test: build/cic$(EXE)
	@$(BIGSTACK) for v in $(V) 2 12; do for t in 1 2 4; do \
	  OMP_NUM_THREADS=$$t ./build/cic$(EXE) $$v test $(NTEST) > build/test.log 2>&1 \
	    || { echo "FAIL: V=$$v, потоков $$t"; cat build/test.log; exit 1; }; \
	  echo "OK   V=$$v, потоков $$t"; \
	done; done

# Гонки в ВАШЕМ коде: cic и исправления fix* (фрагменты hunt* не входят: в них гонки намеренно)
tsan: build/cic_tsan$(EXE) $(foreach f,$(FIX),build/$(f)_tsan$(EXE))
	@$(BIGSTACK) $(call run_tsan,./build/cic_tsan$(EXE) $(V) test 20000)
	@$(foreach f,$(FIX),$(call run_tsan,./build/$(f)_tsan$(EXE) 100000) &&) true

# Охота на гонки: прогон всех фрагментов под TSan (не для CI — в них ошибки)
hunt-tsan: $(foreach h,$(HUNT),build/$(h)_tsan$(EXE))
	@for h in $(HUNT); do \
	  echo "===== $$h"; \
	  OMP_NUM_THREADS=4 TSAN_OPTIONS="ignore_noninstrumented_modules=1" \
	    $(if $(ARCHER_LIB),OMP_TOOL_LIBRARIES="$(ARCHER_LIB)") ./build/$${h}_tsan$(EXE) 100000 2>&1 \
	    | grep -E "WARNING: ThreadSanitizer|^RESULT|SUMMARY" | sort | uniq -c; \
	done

# Замеры: (1) стратегии x потоки на вашем варианте; (2) влияние распределения частиц
bench: all
	@mkdir -p results
	$(BIGSTACK) $(PYTHON) ../tools/bench.py --cmd "./build/cic$(EXE) $(V) {method} {n}" \
	    --threads $(THREADS) --set method=seq,critical,atomic,private,reduction --set n=$(NBENCH) \
	    --repeat $(REPEAT) --out results/methods.csv
	$(BIGSTACK) $(PYTHON) ../tools/bench.py --cmd "./build/cic$(EXE) $(V) {method} {n} {sigma}" \
	    --threads $(SIGMA_THREADS) --set method=atomic,private,reduction --set n=$(NBENCH) \
	    --set sigma=0,0.1,0.01,0.001 --repeat $(REPEAT) --out results/sigma.csv

plots:
	@mkdir -p plots
	$(PYTHON) ../tools/plot.py results/methods.csv --kind time --group method --logy -o plots/methods_time.png
	$(PYTHON) ../tools/plot.py results/methods.csv --kind speedup --group method -o plots/methods_speedup.png
	$(PYTHON) ../tools/plot.py results/sigma.csv --kind time --x sigma --group method --no-ideal -o plots/sigma_time.png

clean: clean-common

.PHONY: all test tsan hunt-tsan bench plots clean
