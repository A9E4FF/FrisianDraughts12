# Helper tools built against the Scan sources.  `make -C tools`; run the tools from the scan/ folder
# (datagen_legacy from scan/tools/legacy).
SRC = ../src
ALL = $(wildcard $(SRC)/*.cpp)
ENGINE = $(filter-out $(SRC)/main.cpp, $(ALL))
NOEVAL = $(filter-out $(SRC)/eval.cpp, $(ENGINE))
CXXF = -std=c++14 -fno-rtti -O2 -mpopcnt -mbmi2 -pthread -I$(SRC)

all: difftest bookdump datagen datagen_legacy trainer selfmatch

difftest: difftest.cpp $(ENGINE)
	g++ $(CXXF) -o $@ $^
bookdump: bookdump.cpp $(ENGINE)
	g++ $(CXXF) -o $@ $^
datagen: datagen.cpp $(ENGINE)
	g++ $(CXXF) -o $@ $^
datagen_legacy: datagen.cpp legacy/eval_legacy.cpp $(NOEVAL)
	g++ $(CXXF) -o $@ $^
trainer: trainer.cpp $(SRC)/nnet.cpp
	g++ -std=c++14 -O3 -pthread -I$(SRC) -o $@ $^
clean:
	rm -rf difftest bookdump datagen datagen_legacy trainer selfmatch obj

# selfmatch: the new and the original evaluation in one program (functions renamed per object file)
OBJDIR = obj
$(OBJDIR)/eval_new.o: $(SRC)/eval.cpp
	@mkdir -p $(OBJDIR)
	g++ $(CXXF) -Deval=eval_new -Deval_init=eval_init_new -c -o $@ $<
$(OBJDIR)/eval_old.o: legacy/eval_legacy.cpp
	@mkdir -p $(OBJDIR)
	g++ $(CXXF) -Deval=eval_old -Deval_init=eval_init_old -c -o $@ $<
selfmatch: selfmatch.cpp $(OBJDIR)/eval_new.o $(OBJDIR)/eval_old.o $(NOEVAL)
	g++ $(CXXF) -o $@ $^
