CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra
TARGET   = simplify
SRC      = simplify.cpp

# Folder containing input CSVs
TEST_DIR = test_cases

# Folder where output files will be written
OUT_DIR  = test_output

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC)

# Run every test case and write results to $(OUT_DIR)/
test: $(TARGET)
	mkdir -p $(OUT_DIR)
	./$(TARGET) $(TEST_DIR)/input_rectangle_with_two_holes.csv    11 > $(OUT_DIR)/output_rectangle_with_two_holes.txt
	./$(TARGET) $(TEST_DIR)/input_cushion_with_hexagonal_hole.csv  13 > $(OUT_DIR)/output_cushion_with_hexagonal_hole.txt
	./$(TARGET) $(TEST_DIR)/input_blob_with_two_holes.csv          17 > $(OUT_DIR)/output_blob_with_two_holes.txt
	./$(TARGET) $(TEST_DIR)/input_wavy_with_three_holes.csv        21 > $(OUT_DIR)/output_wavy_with_three_holes.txt
	./$(TARGET) $(TEST_DIR)/input_lake_with_two_islands.csv        17 > $(OUT_DIR)/output_lake_with_two_islands.txt
	./$(TARGET) $(TEST_DIR)/input_original_01.csv                  99 > $(OUT_DIR)/output_original_01.txt
	./$(TARGET) $(TEST_DIR)/input_original_02.csv                  99 > $(OUT_DIR)/output_original_02.txt
	./$(TARGET) $(TEST_DIR)/input_original_03.csv                  99 > $(OUT_DIR)/output_original_03.txt
	./$(TARGET) $(TEST_DIR)/input_original_04.csv                  99 > $(OUT_DIR)/output_original_04.txt
	./$(TARGET) $(TEST_DIR)/input_original_05.csv                  99 > $(OUT_DIR)/output_original_05.txt
	./$(TARGET) $(TEST_DIR)/input_original_06.csv                  99 > $(OUT_DIR)/output_original_06.txt
	./$(TARGET) $(TEST_DIR)/input_original_07.csv                  99 > $(OUT_DIR)/output_original_07.txt
	./$(TARGET) $(TEST_DIR)/input_original_08.csv                  99 > $(OUT_DIR)/output_original_08.txt
	./$(TARGET) $(TEST_DIR)/input_original_09.csv                  99 > $(OUT_DIR)/output_original_09.txt
	./$(TARGET) $(TEST_DIR)/input_original_10.csv                  99 > $(OUT_DIR)/output_original_10.txt
	@echo "All test cases written to $(OUT_DIR)/"

clean:
	rm -f $(TARGET)
	rm -rf $(OUT_DIR)