# Builds EventPro. Usage:  make        (build)
#                          make run    (build and start)
#                          make clean  (delete the program and the saved data)
CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra

EventPro: src/main.cpp src/app/*.h src/dsa/*.h
	$(CXX) $(CXXFLAGS) -o EventPro src/main.cpp

run: EventPro
	./EventPro

clean:
	rm -f EventPro EventPro.exe eventpro_users.txt eventpro_events.txt \
		eventpro_orders.txt eventpro_checkins.txt eventpro_notifications.txt \
		eventpro_sales_report.txt eventpro_tickets_*.txt
