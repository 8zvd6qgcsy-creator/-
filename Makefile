CC      = gcc
CFLAGS  = -std=c99 -O2 -Wall -Wextra
TARGET  = course_system
OBJS    = main.o model.o linked_list.o avl_tree.o hashmap.o \
          course_db.o persistence.o service.o test.o

# ── 外部排序（附加任务2）─────────────────────
EXTSORT_TARGET = extsort
EXTSORT_OBJS   = extsort_main.o external_sort.o model.o

.PHONY: all clean run test extsort extsort-run extsort-clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

# ── 外部排序编译规则 ────────────────────────

extsort: $(EXTSORT_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

extsort_main.o: extsort_main.c external_sort.h model.h
	$(CC) $(CFLAGS) -c extsort_main.c

external_sort.o: external_sort.c external_sort.h model.h
	$(CC) $(CFLAGS) -c external_sort.c

# 一键运行外部排序
extsort-run: extsort
	./extsort

extsort-clean:
	rm -f $(EXTSORT_OBJS) extsort
	rm -f data_100k.bin sorted_100k.bin sorted_100k.csv
	rm -f test_*.bin test_*_sorted.bin
	rm -rf extsort_tmp

# ── 通用规则 ────────────────────────────────

%.o: %.c %.h
	$(CC) $(CFLAGS) -c $<

# model.o 只依赖 model.h
model.o: model.c model.h
	$(CC) $(CFLAGS) -c model.c

# 测试（生成数据 + 运行）
test: $(TARGET)
	@echo "生成测试数据并运行功能测试..."
	./$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET) data.csv
