CXX = g++-15
CXXFLAGS = -O2 -Wall

TARGET = cache_sim
SRC = cache_simulator.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC)

test: $(TARGET)
	@echo "Running trace1..."
	@./$(TARGET) traces/trace1.txt out1.txt && diff out1.txt correct_outputs/trace1.txt && echo "trace1 PASSED" || echo "trace1 FAILED"
	@echo "Running trace2..."
	@./$(TARGET) traces/trace2.txt out2.txt && diff out2.txt correct_outputs/trace2.txt && echo "trace2 PASSED" || echo "trace2 FAILED"
	@echo "Running trace3..."
	@./$(TARGET) traces/trace3.txt out3.txt && diff out3.txt correct_outputs/trace3.txt && echo "trace3 PASSED" || echo "trace3 FAILED"

clean:
	rm -f $(TARGET) out1.txt out2.txt out3.txt