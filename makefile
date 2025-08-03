CXXFLAGS = -std=c++23 -ggdb

all: table

main.o: main.cpp
	g++ ${CXXFLAGS} -c $^

pdf.o: pdf.cpp
	g++ ${CXXFLAGS} -c $^ -I/usr/include/poppler/cpp

schedule.o: schedule.cpp
	g++ ${CXXFLAGS} -c $^

calendar.o: calendar.cpp
	g++ ${CXXFLAGS} -c $^

table: main.o pdf.o schedule.o calendar.o
	g++ $(CXXFLAGS) $^ -lpoppler -lpoppler-cpp -llcms2 -lfontconfig -lfreetype -lexpat -lz -licuuc -lical -o $@

clean:
	rm -f *.o table
