# ДЗ3. Уравнение теплопроводности: производительность.
# Цели: all test tsan bench plots clean
include ../common.mk

# ===== УКАЖИТЕ СВОЙ ВАРИАНТ =====
V     ?= 4
# =================================
STEPS ?= 50                     # шагов по времени в замерах масштабирования

all: build/heat$(EXE) build/stream$(EXE)

# Корректность: A и B побитово совпадают с seq; seq сходится со вторым порядком
test: build/heat$(EXE)
	@for t in $(TEST_THREADS); do \
	  OMP_NUM_THREADS=$$t ./build/heat$(EXE) $(V) test > build/test.log 2>&1 \
	    || { echo "FAIL: V=$(V), потоков $$t"; cat build/test.log; exit 1; }; \
	  echo "OK   V=$(V), потоков $$t: A, B и external совпадают с seq, порядок 2"; \
	done

tsan: build/heat_tsan$(EXE)
	@$(call run_tsan,./build/heat_tsan$(EXE) $(V) test)

bench: all
	@mkdir -p results
	# 1. Пропускная способность памяти вашей машины
	$(PYTHON) ../tools/bench.py --cmd "./build/stream$(EXE)" --threads $(THREADS) \
	    --repeat 3 --out results/stream.csv
	# 2. Сильное масштабирование: сетка варианта, A и B против seq
	$(PYTHON) ../tools/bench.py --cmd "./build/heat$(EXE) $(V) {method} strong $(STEPS)" \
	    --threads $(THREADS) --set method=seq,A,B --repeat $(REPEAT) --out results/strong.csv
	# 3. Слабое масштабирование: N = Nw * sqrt(потоков), работа на поток постоянна
	$(PYTHON) ../tools/bench.py --cmd "./build/heat$(EXE) $(V) {method} weak $(STEPS)" \
	    --threads $(THREADS) --set method=A,B --repeat $(REPEAT) --out results/weak.csv
	# 4. Накладные расходы: маленькая сетка, много шагов
	$(PYTHON) ../tools/bench.py --cmd "./build/heat$(EXE) $(V) {method} 128 5000" \
	    --threads $(THREADS) --set method=A,B --repeat $(REPEAT) --out results/small.csv
	# 5. Привязка потоков
	$(PYTHON) ../tools/bench.py --cmd "./build/heat$(EXE) $(V) B strong $(STEPS)" \
	    --threads $(THREADS) --env OMP_PROC_BIND="false;close;spread" --env OMP_PLACES="cores" \
	    --repeat $(REPEAT) --out results/bind.csv

bench-audit: build/heat$(EXE)
	$(PYTHON) ../tools/bench.py --cmd "./build/heat$(EXE) $(V) {method} strong $(STEPS)" \
	    --threads $(THREADS) --set method=A,B,external --repeat $(REPEAT) --out review/bench.csv

plots:
	@mkdir -p plots
	$(PYTHON) ../tools/plot.py results/stream.csv --kind speedup -o plots/stream_speedup.png
	$(PYTHON) ../tools/plot.py results/strong.csv --kind time --group method -o plots/strong_time.png
	$(PYTHON) ../tools/plot.py results/strong.csv --kind speedup --group method -o plots/strong_speedup.png
	$(PYTHON) ../tools/plot.py results/weak.csv --kind time --group method -o plots/weak_time.png
	$(PYTHON) ../tools/plot.py results/small.csv --kind time --group method -o plots/small_time.png
	$(PYTHON) ../tools/plot.py results/bind.csv --kind speedup --group OMP_PROC_BIND -o plots/bind_speedup.png

clean: clean-common

.PHONY: all test tsan bench bench-audit plots clean
