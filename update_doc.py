#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Insert Chapter 6 (附加任务2: External Sort) into llbbooll_完成版.docx.
Formatting matches existing document: twips for spacing/indent,
matching font families and sizes.
"""

from docx import Document
from docx.shared import Pt
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml.ns import qn
from docx.oxml import OxmlElement

SRC = "/Users/liubin/Desktop/课程设计资料/llbbooll_完成版.docx"
LQ = '“'  # "
RQ = '”'  # "

# ═══ Twips-based spacing constants (matching existing document) ═══
# 1 pt = 20 twips
SP_BEFORE_CH  = 120   # Chapter title: 6pt before
SP_AFTER_CH   = 120   # Chapter title: 6pt after
SP_BEFORE_S1  = 120   # 2nd-level (6.1): 6pt before
SP_AFTER_S1   = 60    # 2nd-level: 3pt after
SP_BEFORE_S2  = 60    # 3rd-level (6.2.1): 3pt before
SP_AFTER_S2   = 60    # 3rd-level: 3pt after
LS_BODY       = 360   # Body line spacing: 360/240 = 1.5
LS_HEADER     = 432   # Header line spacing: 432/240 = 1.8
IND_BODY      = 420   # First line indent: 420 twips = 21pt

SZ_CH  = 28   # Chapter title: 28 half-pts = 14pt
SZ_S1  = 24   # Section: 24 half-pts = 12pt
SZ_S2  = 24   # Sub-section: 24 half-pts = 12pt
SZ_BD  = 24   # Body: 24 half-pts = 12pt
SZ_CD  = 18   # Code: 18 half-pts = 9pt
SZ_TB  = 21   # Table: 21 half-pts = 10.5pt
SZ_TC  = 20   # Table caption: 20 half-pts = 10pt

# Font names (all 3 positions: ascii, hAnsi, eastAsia)
F_CH  = '黑体'     # 黑体
F_BD  = '宋体'     # 宋体
F_CD  = 'Courier New'
F_T   = 'Times New Roman'


def make_para(text, font_east=F_BD, font_west=F_T, sz_half=SZ_BD,
              bold=False, ls=None, sb=0, sa=0, indent=0,
              align=None, bg=None):
    """Build w:p element. spacing in twips, sz in half-points."""
    p = OxmlElement('w:p')
    pPr = OxmlElement('w:pPr')

    # Spacing
    sp = OxmlElement('w:spacing')
    has_sp = False
    if ls is not None:
        sp.set(qn('w:line'), str(ls))
        sp.set(qn('w:lineRule'), 'auto')
        has_sp = True
    if sb:
        sp.set(qn('w:before'), str(sb))
        has_sp = True
    if sa:
        sp.set(qn('w:after'), str(sa))
        has_sp = True
    if has_sp:
        pPr.append(sp)

    # Indent
    if indent:
        ind = OxmlElement('w:ind')
        ind.set(qn('w:firstLine'), str(indent))
        pPr.append(ind)

    # Alignment
    if align == 'center':
        jc = OxmlElement('w:jc')
        jc.set(qn('w:val'), 'center')
        pPr.append(jc)

    # Background
    if bg:
        sh = OxmlElement('w:shd')
        sh.set(qn('w:fill'), bg)
        sh.set(qn('w:val'), 'clear')
        pPr.append(sh)

    p.append(pPr)

    # Run
    if text:
        r = OxmlElement('w:r')
        rPr = OxmlElement('w:rPr')
        rf = OxmlElement('w:rFonts')
        rf.set(qn('w:ascii'), font_east)   # Chinese font for all
        rf.set(qn('w:hAnsi'), font_east)
        rf.set(qn('w:eastAsia'), font_east)
        rPr.append(rf)
        sz_el = OxmlElement('w:sz')
        sz_el.set(qn('w:val'), str(sz_half))
        rPr.append(sz_el)
        if bold:
            b_el = OxmlElement('w:b')
            rPr.append(b_el)
        r.append(rPr)
        t = OxmlElement('w:t')
        t.set(qn('xml:space'), 'preserve')
        t.text = text
        r.append(t)
        p.append(r)

    return p


# ═══ Build content ═══
C = []

def ch(t):
    """Chapter title: 黑体 14pt bold, sb=sa=6pt"""
    C.append(make_para(t, F_CH, F_CH, SZ_CH, bold=True,
                       sb=SP_BEFORE_CH, sa=SP_AFTER_CH))

def s1(t):
    """2nd-level section: 黑体 12pt bold, sb=6pt sa=3pt"""
    C.append(make_para(t, F_CH, F_CH, SZ_S1, bold=True,
                       sb=SP_BEFORE_S1, sa=SP_AFTER_S1))

def s2(t):
    """3rd-level sub-section: 宋体 12pt bold, sb=sa=3pt"""
    C.append(make_para(t, F_BD, F_T, SZ_S2, bold=True,
                       sb=SP_BEFORE_S2, sa=SP_AFTER_S2))

def body(t):
    """Body: 宋体 12pt, ls=1.5, indent=21pt"""
    C.append(make_para(t, F_BD, F_T, SZ_BD, ls=LS_BODY, indent=IND_BODY))

def code(t):
    """Code: Courier New 9pt, gray bg, single-spaced"""
    C.append(make_para(t, F_BD, F_CD, SZ_CD, ls=240, bg='F5F5F5'))

def tcap(t):
    """Table caption: 宋体 10pt bold, centered, sb=6pt"""
    C.append(make_para(t, F_BD, F_T, SZ_TC, bold=True,
                       align='center', sb=SP_BEFORE_S1))


# ════════════════════════════════════════
# Chapter 6 Content
# ════════════════════════════════════════

ch('第6章 附加任务2：内存受限环境下的外部排序')

# ── 6.1 ──
s1('6.1 任务描述')
body(
    f'附加任务2要求模拟内存仅能容纳1000条记录的极端受限场景，'
    f'对10万条选课记录按学号进行外部排序。具体要求包括：使用多路归并排序算法实现外部排序；'
    f'排序过程中需输出中间过程信息（如每轮归并的读写次数、临时文件数量等）；'
    f'分析外部排序的I/O开销与时间复杂度。'
)
body(
    f'外部排序与常规内存排序的本质区别在于I/O模式的改变：常规排序算法'
    f'（如快速排序、归并排序）假设所有数据常驻内存，仅关注CPU比较次数；'
    f'而外部排序必须在有限内存的强约束下工作，需要精心设计数据在内存与外存之间的'
    f'流动策略，使得I/O操作（磁盘读写）成为时间复杂度分析中不可忽视的核心因素。'
    f'本任务的工程意义在于培养学生对存储层次的认知——理解当数据规模超出内存容量时，'
    f'算法设计范式的根本性转变，以及I/O复杂度作为独立分析维度的重要性。'
)
body(
    f'本方案严格遵循以下核心约束：'
    f'（1）任意时刻内存中驻留的记录数不超过1000条；'
    f'（2）所有排序和归并操作仅依赖C标准库，不使用任何第三方库或STL；'
    f'（3）快速排序、小根堆等核心数据结构全部自主实现；'
    f'（4）排序结果的正确性通过逐条验证程序保证。'
)

# ── 6.2 ──
s1('6.2 算法设计')
body(
    f'外部排序是处理{LQ}数据量远超内存容量{RQ}场景的经典算法。'
    f'当待排序数据无法一次性全部加载到内存中时，必须借助外部存储设备（如磁盘）'
    f'作为中间媒介，通过多次I/O操作和局部排序的协同来达成全局有序。'
    f'本任务的核心策略是将排序过程分解为两个阶段，'
    f'分别解决{LQ}局部有序{RQ}和{LQ}全局有序{RQ}两个子问题。'
)

s2('6.2.1 外部排序总体流程')
body(
    f'算法的整体流程如下：'
    f'（1）将输入数据分批次读入内存，每次不超过内存限制（1000条）；'
    f'（2）在内存中对每批数据内部排序，形成有序的初始归并段并写入临时文件；'
    f'（3）通过多轮K路归并，将多个小段逐步合并为更大的有序段；'
    f'（4）最终合并为一个完全有序的输出文件。'
    f'此流程可保证无论数据量多大，内存使用量始终被控制在1000条以内，'
    f'实现了严格的O(M)空间复杂度约束。'
)
body(
    f'算法参数设定：内存限制M=1000条记录，归并路数K=10。'
    f'在此参数配置下，10万条记录将产生100个初始归并段'
    f'（初段数量=ceil(N/M)=ceil(100,000/1,000)=100）。'
    f'每个初段在内存中通过快速排序完成内部排序后写入独立的临时文件。'
    f'随后进入K路归并阶段：第1轮将100个初段以每组10路归并为10个中间段，'
    f'第2轮将10个中间段归并为1个最终有序段。'
    f'总共需要ceil(log10(100))=2轮归并。'
)

s2('6.2.2 阶段一：生成初始归并段')
body(f'阶段一的核心操作是{LQ}分段读取、内部排序、顺序写出{RQ}。具体流程如下：')
body(
    f'（1）从输入文件（data_100k.bin，二进制格式存储）中每次读取最多1000条'
    f'选课记录到内存缓冲区中。'
)
body(
    f'（2）对读入的1000条记录调用快速排序（自实现，采用三数取中法优化pivot选取，'
    f'小区间切为插入排序以减少递归开销），按学号（student_id字段）进行升序排列。'
)
body(
    f'（3）将排序后的有序子序列（即一个初始归并段）写入独立的临时二进制文件'
    f'（命名规则：run_p0_s{0}.bin，{0}为段序号），并记录写入的记录条数。'
)
body(
    f'（4）重复上述步骤直至输入文件的全部100,000条记录处理完毕，'
    f'共产生100个初始归并段（序号0~99）。'
)
body(
    f'本阶段产生的每个归并段内部均为按学号严格有序的，为后续K路归并提供了基础输入。'
    f'阶段一的总I/O量为200,000次记录级读写（读100k+写100k），'
    f'内存使用量始终小于等于1000条记录。'
)

s2('6.2.3 阶段二：K路归并排序')
body(
    f'阶段二通过多轮K路归并将多个有序小段合并为更大的有序段，'
    f'直至产生唯一的全局有序文件。每次归并使用一个小根堆维护K个输入缓冲区中的'
    f'当前最小值，堆中每个元素包含一条记录及其来源段标识，'
    f'堆顶始终为当前所有输入中的最小记录。'
)
body('单次K路归并的操作步骤如下：')
body(
    f'（1）打开K个有序输入临时文件，从每个文件中读取第一条记录，'
    f'共K条记录插入小根堆中。'
)
body(
    f'（2）从小根堆中取出堆顶元素（即当前最小的记录），将其写入输出缓冲区。'
    f'若输出缓冲区已满（达到OUTPUT_BUF_SIZE条），则将缓冲区刷写到输出文件。'
)
body(
    f'（3）从刚取出记录所对应的输入文件中读取下一条记录插入小根堆中，'
    f'维持堆中有来自各个活跃段的最新记录。若该输入文件已读完，'
    f'则标记该段为已耗尽，不再参与后续归并。'
)
body(
    f'（4）重复步骤（2）和（3），直至小根堆为空'
    f'（所有K个输入文件均已读完），此时输出文件为一个完全有序的归并段。'
)
body(
    f'内存分配策略：在K=10路归并配置下，总内存1000条记录被划分为11份——'
    f'10个输入缓冲区各容纳约90条记录，1个输出缓冲区容纳约90条记录。'
    f'小根堆额外占用O(K)=O(10)的内存空间，可忽略不计。'
    f'此内存管理策略保证在任何时刻占用的总记录数均不超过1000条的硬性限制。'
)
body(
    f'多轮归并机制：100个初段经过第1轮归并（每组K=10路合并为1段）后缩减为10个中间段，'
    f'第2轮归并将10个中间段合并为1个最终有序段。'
    f'每轮归并结束后删除上一轮的旧临时文件以释放磁盘空间。'
)

# ── 6.3 ──
s1('6.3 核心数据结构')
body(
    f'为实现内存受限场景下的外部排序，本方案设计了两个关键数据结构：'
    f'用于K路归并的小根堆（MinHeap）和用于记录排序过程统计信息的SortStats结构体。'
)

s2('6.3.1 小根堆节点与堆结构')
code(
    '/* K路归并的堆节点：存储一条来自某个归并段的记录 */\n'
    'typedef struct {\n'
    '    CourseRecord record;       /* 当前记录 */\n'
    '    int run_index;             /* 来源归并段编号（0~K-1） */\n'
    '} HeapNode;\n'
    '\n'
    '/* 小根堆：用于K路归并中高效选取最小值，data[0]为哨兵 */\n'
    'typedef struct {\n'
    '    HeapNode *data;            /* 堆数组 */\n'
    '    int size;                  /* 当前堆中元素个数 */\n'
    '    int capacity;              /* 堆容量（=K） */\n'
    '} MinHeap;'
)

s2('6.3.2 排序统计信息结构')
code(
    '/* 排序过程统计：记录I/O次数、比较次数、耗时等关键指标 */\n'
    'typedef struct {\n'
    '    long long record_reads;    /* 累计读取记录数 */\n'
    '    long long record_writes;   /* 累计写入记录数 */\n'
    '    long long comparisons;     /* 累计比较次数 */\n'
    '    int temp_files_created;    /* 创建的临时文件总数 */\n'
    '    int max_temp_files;        /* 峰值同时存在的临时文件数 */\n'
    '    int merge_passes;          /* 归并轮数（Pass数） */\n'
    '    double elapsed_seconds;    /* 总耗时（秒） */\n'
    '    int initial_runs;          /* 初段数量 */\n'
    '    int total_records;         /* 处理的记录总数 */\n'
    '} SortStats;'
)

# ── 6.4 ──
s1('6.4 关键代码片段')
body(
    f'本节展示外部排序实现中的三个核心代码片段：用于内部排序的快速排序算法、'
    f'用于K路归并的小根堆操作、以及K路归并的主循环逻辑。'
    f'完整源代码见源文件external_sort.c和external_sort.h。'
)

s2('6.4.1 快速排序（内部排序）')
code(
    '/* 快速排序（递归）—— 用于内存中对每个初始段进行内部排序\n'
    ' * 采用三数取中法选pivot，小区间切换插入排序以减少递归开销 */\n'
    'static void quicksort_records(CourseRecord *arr,\n'
    '        int low, int high, long long *comparisons) {\n'
    '    if (low + 10 <= high) {             // 大区间用快排\n'
    '        int pi = partition(arr, low, high, comparisons);\n'
    '        quicksort_records(arr, low, pi-1, comparisons);\n'
    '        quicksort_records(arr, pi+1, high, comparisons);\n'
    '    } else if (low < high) {            // 小区间用插入排序\n'
    '        for (int i = low+1; i <= high; i++) {\n'
    '            CourseRecord key = arr[i];\n'
    '            int j = i - 1;\n'
    '            while (j >= low && cmp(&arr[j], &key) > 0)\n'
    '                arr[j+1] = arr[j--];\n'
    '            arr[j+1] = key;\n'
    '        }\n'
    '    }\n'
    '}'
)

s2('6.4.2 小根堆操作（K路归并核心）')
code(
    '/* 小根堆下沉操作 —— 时间复杂度 O(log K)，空间复杂度 O(1) */\n'
    'static void heap_sift_down(MinHeap *heap,\n'
    '        int idx, long long *comparisons) {\n'
    '    HeapNode tmp = heap->data[idx];\n'
    '    int child;\n'
    '    while (2 * idx <= heap->size) {\n'
    '        child = 2 * idx;\n'
    '        if (child < heap->size) {\n'
    '            (*comparisons)++;\n'
    '            if (cmp_student_id(\n'
    '                    heap->data[child].record.student_id,\n'
    '                    heap->data[child+1].record.student_id) > 0)\n'
    '                child++;\n'
    '        }\n'
    '        (*comparisons)++;\n'
    '        if (cmp_student_id(tmp.record.student_id,\n'
    '                heap->data[child].record.student_id) <= 0)\n'
    '            break;\n'
    '        heap->data[idx] = heap->data[child];\n'
    '        idx = child;\n'
    '    }\n'
    '    heap->data[idx] = tmp;\n'
    '}'
)

s2('6.4.3 K路归并主循环')
code(
    '/* K路归并主循环：不断从堆中取最小记录写入输出，\n'
    ' * 并从对应输入段补充新记录 */\n'
    'while (!heap_empty(heap)) {\n'
    '    HeapNode min_node = heap_pop(heap, &stats->comparisons);\n'
    '    out_buf[out_pos++] = min_node.record;\n'
    '    if (out_pos >= OUTPUT_BUF_SIZE) {      // 输出缓冲区满，刷到文件\n'
    '        fwrite(out_buf, sizeof(CourseRecord), out_pos, fout);\n'
    '        stats->record_writes += out_pos;\n'
    '        out_pos = 0;\n'
    '    }\n'
    '    int src = min_node.run_index;           // 从同一输入段补充\n'
    '    if (!exhausted[src]) {\n'
    '        CourseRecord rec;\n'
    '        if (fread(&rec, sizeof(CourseRecord), 1, fin[src]) == 1) {\n'
    '            stats->record_reads++;\n'
    '            heap_push(heap, (HeapNode){rec, src},\n'
    '                      &stats->comparisons);\n'
    '        } else {\n'
    '            exhausted[src] = 1;\n'
    '            fclose(fin[src]);\n'
    '        }\n'
    '    }\n'
    '}'
)

# ── 6.5 ──
s1('6.5 测试与结果分析')

s2('6.5.1 测试环境')
body(
    f'开发测试环境为macOS操作系统，使用GCC编译器（C99标准）进行编译与运行。'
    f'为验证跨平台兼容性，同时也在Windows 11环境下通过MinGW-w64 GCC编译测试，'
    f'确保代码的可移植性和多环境一致性。排序对象是随机生成的10万条选课记录，'
    f'每条记录包含学号、姓名、学院、课程编号、课程名称、学分、学期、选课日期、'
    f'成绩共9个字段，数据随机分布在多个入学年份（2020-2024）、7个学院、12门课程之间，'
    f'覆盖全部成绩区间（0-100分）和不同选课日期，充分体现真实教务数据的多样性特征。'
)

s2('6.5.2 测试结果')
body(
    f'执行10万条记录的外部排序，整个过程耗时0.062秒（macOS环境），'
    f'排序后通过验证程序对全部100,000条记录逐条检查，'
    f'确认所有记录均按学号严格升序排列，无任何顺序错误。'
    f'排序过程中的详细统计信息如下表所示。'
)

tcap('表6-1 外部排序过程统计信息')

s2('6.5.3 I/O开销分析')
body(
    f'每个归并段的大小等同于一次内存加载量（1000条记录），每条记录约212字节，'
    f'因此每个归并段约为212KB。在完整的排序过程中，每个归并段经历多次合并与拆分，'
    f'逐步归并为一个有序输出文件。'
)
body(
    f'阶段一（生成初段）：从输入文件读取N=100,000条记录，'
    f'并向临时文件写入100,000条记录，该阶段共产生100个初始归并段，'
    f'I/O操作总量为200,000次记录级读写。'
)
body(
    f'阶段二（K路归并）：共进行2轮归并。第1轮将100个初段以每组10路归并为10个中间段，'
    f'读写各100,000条记录；第2轮将10个中间段归并为最终有序文件，'
    f'读写各100,000条记录。2轮归并共产生400,000次记录级I/O操作。'
)
body(
    f'综上，总I/O操作次数=200,000+400,000=600,000次记录级读写，'
    f'总数据量约600,000×212字节=127.2MB。'
)
body(
    f'I/O复杂度分析：设N为总记录数，M为内存容量，K为归并路数，'
    f'则归并轮数P=ceil(log_K(N/M))。阶段一读写2N次，阶段二每轮读写2N次共P轮。'
    f'总I/O次数=2N+2NP=2N(1+ceil(log_K(N/M)))，'
    f'即I/O复杂度为O(N log_K(N/M))。'
    f'此公式揭示了外部排序的I/O开销与数据规模N、内存限制M及归并路数K之间的定量关系。'
)

s2('6.5.4 时间复杂度分析')
body(
    f'设N=100,000（总记录数），M=1,000（内存容量），K=10（归并路数）。'
)
body(
    f'（1）阶段一（生成初始归并段）时间复杂度：共产生N/M=100个初段，'
    f'每个初段在内存中通过快速排序完成内部排序，复杂度为O(M log M)。'
    f'总复杂度为O((N/M)·M log M)=O(N log M)'
    f'约100,000×log2(1000)约1,000,000次比较。'
)
body(
    f'（2）阶段二（K路归并）时间复杂度：需要ceil(log_K(N/M))=ceil(log10(100))=2轮归并。'
    f'每轮归并处理全部N条记录，堆操作每次取最小值需O(log K)时间。'
    f'单轮复杂度为O(N log K)，总复杂度为O(N log K×ceil(log_K(N/M)))'
    f'约100,000×log2(10)×2约664,000次比较。'
)
body(
    f'（3）总时间复杂度：O(N log M + N log K×ceil(log_K(N/M)))=O(N log N)。'
    f'实测约1,795,292次比较，与理论分析基本吻合。'
)
body(
    f'（4）空间复杂度：排序过程中仅需在内存中维护最多M=1000条记录'
    f'（含K路输入缓冲区、输出缓冲区和小根堆），空间复杂度为O(M)=O(1000)，'
    f'与总数据量N无关，符合内存受限环境的设计约束。'
)


# ════════════════════════════════════════
# Insert into document
# ════════════════════════════════════════

def set_cell_font(cell, text, cn, en, sz, bold=False):
    cell.text = ''
    run = cell.paragraphs[0].add_run(text)
    run.font.size = Pt(sz / 2)  # half-pts to Pt
    run.bold = bold
    run.font.name = en
    run._element.rPr.rFonts.set(qn('w:eastAsia'), cn)
    cell.paragraphs[0].alignment = WD_ALIGN_PARAGRAPH.CENTER

print(f'读取文档 ({len(C)} elements)...')
doc = Document(SRC)

# Find 参考文献
ref_idx = None
for i, p in enumerate(doc.paragraphs):
    if p.text.strip() == '参考文献' and i > 400:
        ref_idx = i
        break
if ref_idx is None:
    print('Error: not found')
    exit(1)

ref_el = doc.paragraphs[ref_idx]._element

# Insert paragraph elements (natural order: first inserted = farthest from ref)
for el in C:
    ref_el.addprevious(el)

# Find table caption and insert table right after it
tc_el = None
prev = ref_el.getprevious()
while prev is not None:
    texts = prev.findall('.//' + qn('w:t'))
    for t_el in texts:
        if t_el.text and '表6-1' in t_el.text:
            tc_el = prev
            break
    if tc_el is not None:
        break
    prev = prev.getprevious()

if tc_el is not None:
    next_el = tc_el.getnext()
    table = doc.add_table(rows=15, cols=3, style='Table Grid')
    next_el.addprevious(table._element)

    headers = ['统计项', '数值', '说明']
    data = [
        ['总记录数', '100,000', '选课记录条数'],
        ['内存限制', '1,000条/次', '模拟极端受限场景'],
        ['归并路数K', '10', '每次合并10个有序段'],
        ['初始归并段数', '100', 'ceil(100,000/1,000)'],
        ['归并轮数(Pass)', '2', '100段→10段→1段'],
        ['临时文件总数', '111', '100初段+10中间段+1最终'],
        ['峰值临时文件数', '100', '阶段一结束时'],
        ['记录读取次数', '300,000', '阶段一+两轮归并各100k'],
        ['记录写入次数', '300,000', '与读取对称'],
        ['总I/O次数', '600,000', '读写合计'],
        ['总I/O数据量', '121.25 MB', '约600k×212字节'],
        ['比较次数', '1,795,292', '含内部排序+堆操作'],
        ['排序耗时', '0.062秒', '不含数据生成时间'],
        ['验证结果', '通过', '100k条全部按学号升序'],
    ]

    for j, h in enumerate(headers):
        set_cell_font(table.rows[0].cells[j], h, F_BD, F_T, SZ_TB, bold=True)
        sh = OxmlElement('w:shd')
        sh.set(qn('w:fill'), 'D9E2F3')
        sh.set(qn('w:val'), 'clear')
        table.rows[0].cells[j]._element.get_or_add_tcPr().append(sh)

    for i, row in enumerate(data):
        for j, val in enumerate(row):
            set_cell_font(table.rows[i+1].cells[j], val, F_BD, F_T, SZ_TB)

doc.save(SRC)
print('Done.')
