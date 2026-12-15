CC = gcc
CXX = g++
CFLAGS = -O2 -Wall
CXXFLAGS = -O2 -Wall

TARGETS = SERDA.exe THP.exe FVAM.exe VAM.exe SAM.exe IHW.exe RBSM.exe CSM.exe \
          BCE.exe JHM.exe LCM.exe NWCM.exe RCWMCAM.exe SSM.exe TOCM-TDM1.exe \
          stepping_stone.exe benchmark.exe

all: $(TARGETS)

SERDA.exe: src/SERDA.c
	$(CC) $(CFLAGS) src/SERDA.c -o SERDA.exe

THP.exe: src/THP.c
	$(CC) $(CFLAGS) src/THP.c -o THP.exe

FVAM.exe: src/FVAM.c
	$(CC) $(CFLAGS) src/FVAM.c -o FVAM.exe

VAM.exe: src/VAM.c
	$(CC) $(CFLAGS) src/VAM.c -o VAM.exe

SAM.exe: src/SAM.c
	$(CC) $(CFLAGS) src/SAM.c -o SAM.exe

IHW.exe: src/IHW.c
	$(CC) $(CFLAGS) src/IHW.c -o IHW.exe

RBSM.exe: src/RBSM.cpp
	$(CXX) $(CXXFLAGS) src/RBSM.cpp -o RBSM.exe

CSM.exe: src/CSM.cpp
	$(CXX) $(CXXFLAGS) src/CSM.cpp -o CSM.exe

BCE.exe: src/baru/BCE.c
	$(CC) $(CFLAGS) src/baru/BCE.c -o BCE.exe

JHM.exe: src/baru/JHM.c
	$(CC) $(CFLAGS) src/baru/JHM.c -o JHM.exe

LCM.exe: src/baru/LCM.cpp
	$(CXX) $(CXXFLAGS) src/baru/LCM.cpp -o LCM.exe

NWCM.exe: src/baru/NWCM.cpp
	$(CXX) $(CXXFLAGS) src/baru/NWCM.cpp -o NWCM.exe

RCWMCAM.exe: src/baru/RCWMCAM.c
	$(CC) $(CFLAGS) src/baru/RCWMCAM.c -o RCWMCAM.exe -lm

SSM.exe: src/baru/SSM.c
	$(CC) $(CFLAGS) src/baru/SSM.c -o SSM.exe

TOCM-TDM1.exe: src/baru/TOCM-TDM1.c
	$(CC) $(CFLAGS) src/baru/TOCM-TDM1.c -o TOCM-TDM1.exe

stepping_stone.exe: src/stepping_stone.c src/SERDA.c
	$(CC) $(CFLAGS) src/stepping_stone.c -o stepping_stone.exe

benchmark.exe: src/benchmark.cpp
	$(CXX) $(CXXFLAGS) src/benchmark.cpp -o benchmark.exe

benchmark69: all
	benchmark.exe dataset/dataset69 results/dataset69

benchmark96: all
	benchmark.exe dataset/dataset96 results/dataset96

benchmark: all
	benchmark.exe

clean:
ifeq ($(OS),Windows_NT)
	-del /Q /F $(TARGETS) *.o 2>nul || exit 0
else
	rm -f $(TARGETS) *.o
endif
