KAYNAK = src/*.c src/common/*.c
BASLIK = src/*.h src/common/*.h
AYAR ?= src/config/ayar.txt

proje: $(KAYNAK) $(BASLIK)
	gcc -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -pthread $(KAYNAK) -o proje

.PHONY: run clean test9 deney3 hizli deneyler
run: proje
	./proje "$(AYAR)"

clean:
	rm -f proje

test9: proje
	mkdir -p logs
	./proje src/config/kisa.txt > logs/normal.log
	./proje src/config/kisa.txt --deadlock > logs/kisa.log
	grep -E '^Kilitlenme = 0 ' logs/normal.log
	grep '^DEADLOCK #' logs/kisa.log
	grep -E '^Kilitlenme = 1 ' logs/kisa.log
	grep -E '^([AB] \| |Kilitlenme = )' logs/kisa.log

deney3: proje
	mkdir -p logs
	./proje src/config/deney3.txt --deadlock > logs/deney3.log
	grep '^DEADLOCK #' logs/deney3.log
	grep -E '^([AB] \| |Kilitlenme = )' logs/deney3.log

hizli: proje
	bash src/deneyler.sh kisa

deneyler: proje
	bash src/deneyler.sh tam
