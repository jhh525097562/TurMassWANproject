import os,sys
import struct
import re

def find_code_size(listline):
    for key in ram_start_addr.keys():
        i=listline.find(key)
        if i > 0:
            linepart=re.split(r"[ ]+",listline[i:-1])
            ram_start_addr[key]=linepart[2]
            ram_size[key]=linepart[4]

def get_code_size_from_ld(ld_file_name):
    """从 ld 文件中解析 __ILM_FLASH_SIZE 后面的大小，并转换成 a * 1024 的格式。"""
    with open(ld_file_name, 'r', encoding='utf-8') as ld_file:
        ld_content = ld_file.read()
        match = re.search(r'__ILM_FLASH_SIZE\s*=\s*(0x[0-9A-Fa-f]+);?', ld_content)
        if match:
            code_size = int(match.group(1), 16)
            return f"{code_size // 1024} * 1024"  # 转换成 a * 1024 的格式
        else:
            raise ValueError("未找到 __ILM_FLASH_SIZE 定义，或格式不正确。")

if len(sys.argv) < 3:
    print("Usage: %s info_of_readelf ld_file" % (sys.argv[0]))
    sys.exit()

code_section=[".init",".ilalign",".text",".rodata",".reserved",".lalign", ".ram_code",".data",".code_backup"]
code_section2 = [".ram_code", ".code_backup"]
data_section=[".ram_code",".data",".bss",".stack"]
ram_start_addr={}

#add item to dict
for section in code_section:
    ram_start_addr[section]=""
	
for section in code_section2:
    ram_start_addr[section]=""
	
for section in data_section:
    ram_start_addr[section]=""

#copy two same dict
ram_size=ram_start_addr.copy()
ram_percent=ram_start_addr.copy()

#system parameter
list_file_name=sys.argv[1]
ld_file_name = sys.argv[2]
CODE_SIZE = int(get_code_size_from_ld(ld_file_name).split(" * ")[0]) * 1024  # 从 ld 文件获取大小
IRAM_SIZE = 138 * 1024;
IRAM_BACK_SIZE = 22 * 1024;
DRAM_SIZE=64 * 1024

# 动态调整 code_section
if CODE_SIZE <= IRAM_SIZE:
    code_section = [".init", ".ilalign", ".text", ".rodata", ".reserved", ".lalign", ".ram_code", ".data"]
else:
    code_section = [".init", ".ilalign", ".text", ".rodata", ".reserved", ".lalign", ".data"]

dramsize=0
iramsize=0
iramsize2=0

#get section info from file
f_list=None
try:
    f_list=open(list_file_name,'r')
    while True:
        line = f_list.readline()
        if line:
            find_code_size(line.strip())
        else:
            break
except OSError as reason:
    print(reason)
    sys.exit()
finally:
    if f_list in locals():
        f_list.close()

#code ram size and percent
for key in code_section:
    if ram_size[key] !='':
        size=int(ram_size[key],base=16)
        iramsize += size
        #iramsize+=size
        ram_percent[key]='{:.2f}'.format(size*100/IRAM_SIZE)
        
#code ram size and percent
if CODE_SIZE > IRAM_SIZE:
    for key in code_section2:
        if ram_size[key] !='':
            size=int(ram_size[key],base=16)
            iramsize2 += size
            #iramsize2+=size
            ram_percent[key]='{:.2f}'.format(size*100/IRAM_BACK_SIZE)

#data ram size and percent
for key in data_section:
    if ram_size[key] !='':
        size=int(ram_size[key],base=16)
        dramsize+=size
        ram_percent[key]='{:.2f}'.format(size*100/DRAM_SIZE)

#free space
dram_free_space=DRAM_SIZE-dramsize
iram_free_space=IRAM_SIZE-iramsize
iram_back_free_space=IRAM_BACK_SIZE-iramsize2

#output section info
print("-"*75)
print(" %-20s%-20s%-20s\t%-20s"%("Name","Addr","Size","Percentage"))
for key in ram_start_addr.keys():
    if ram_size[key] !='':
        size=int(ram_size[key],base=16)
        ram_size_str=ram_size[key]+"("+str(size)+")"
        print(" %-20s%-20s%-20s\t%s%%"%(key,ram_start_addr[key],ram_size_str,ram_percent[key]))
print("-"*75)

#output summary info
dram_size_str=' DRAM Used:{:d}/{:d}'.format(dramsize,DRAM_SIZE)
dram_free_space_str='Free Space:' +'{:d}'.format(dram_free_space)
iram_size_str=' IRAM Used:{:d}/{:d}'.format(iramsize,IRAM_SIZE)
iram_free_space_str='Free Space:' +'{:d}'.format(iram_free_space)
if CODE_SIZE > IRAM_SIZE:
    iram_back_size_str=' IRAM2 Used:{:d}/{:d}'.format(iramsize2,IRAM_BACK_SIZE)
    iram_back_free_space_str='Free Space:' +'{:d}'.format(iram_back_free_space)
print("%-20s\t\t%-20s\t\tUsed Percent:%.2f%%"%(iram_size_str,iram_free_space_str,iramsize*100/IRAM_SIZE))
if CODE_SIZE > IRAM_SIZE:
    print("%-20s\t\t%-20s\t\tUsed Percent:%.2f%%"%(iram_back_size_str,iram_back_free_space_str,iramsize2*100/IRAM_BACK_SIZE))
print("%-20s\t\t%-20s\t\tUsed Percent:%.2f%%\n"%(dram_size_str,dram_free_space_str,dramsize*100/DRAM_SIZE))



