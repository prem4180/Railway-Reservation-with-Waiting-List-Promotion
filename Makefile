CXX      = g++
CXXFLAGS = -std=c++11 -Wall -Wextra

railway: src/railway_reservation.cpp
	$(CXX) $(CXXFLAGS) src/railway_reservation.cpp -o railway

run: railway
	./railway

demo: railway
	./railway demo

clean:
	rm -f railway transactions.log
