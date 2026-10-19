import os,sys
import struct
import re
try:
    from intelhex import IntelHex
except:
    os.system('pip install intelhex')
    from intelhex import IntelHex


INDENT = '  '
INLIST = '- '


def get_code_size_from_ld(ld_path):
    """从 ld 文件中解析 __ILM_FLASH_SIZE 后面的大小。"""
    with open(ld_path, 'r', encoding='utf-8') as ld_file:
        ld_content = ld_file.read()
        match = re.search(r'__ILM_FLASH_SIZE\s*=\s*(0x[0-9A-Fa-f]+);?', ld_content)
        if match:
            return int(match.group(1), 16)
        else:
            raise ValueError("未找到 __ILM_FLASH_SIZE 定义，或格式不正确。")


def bytes_to_hex_file(hex_path, b_stream, b_length):
    print(hex_path, len(b_stream) , b_length)
    f_out = open(hex_path, 'w')
    b_min_length = min(len(b_stream) , b_length)
    b_max_length = max(len(b_stream) , b_length)
    for i in range(0, b_max_length-4, 4):
        if i < b_min_length:
            x = 0
            X = struct.unpack('%dB' % (len(b_stream[i:i + 4])), b_stream[i:i + 4])
            for i in range(len(X)):
                x += X[i] << (i*8)
        else:
            x = 0
        f_out.write('%08X\n' % x)
    f_out.write('%08X\n' % b_min_length)
    f_out.close()


def bytes_to_hex_str(b_stream, b_length):
    #print(len(b_stream) , b_length)
    hex_str = ''
    b_min_length = min(len(b_stream) , b_length)
    
    for i in range(0, b_min_length, 4):
        x = 0
        X = struct.unpack('%dB' % (len(b_stream[i:i + 4])), b_stream[i:i + 4])
        for i in range(len(X)):
            x += X[i] << (i*8)
        hex_str = hex_str + '%08X\n' % x
 
    return hex_str


code_start = 0xc200D800
code_end = 0
data_start = 0x00080000
data_end = 0
data_size = 0x00010000 - 8 #8 Bytes for boot parameters

fin = sys.argv[1]
ld_path = sys.argv[2]
code_size = get_code_size_from_ld(ld_path)

ih = IntelHex(fin)
segments = ih.segments()
if segments:
    #print("{:s}data:".format(INDENT))
    for s in segments:
        print("{:s}{:s}{{ first: 0x{:08X}, last: 0x{:08X}, length: 0x{:08X} }}".format(INDENT, INLIST, s[0], s[1]-1, s[1]-s[0]))
        start = s[0]
        end = s[1]
        size = s[1]-s[0]
        if end >= code_start and end <= (code_start + code_size):
            code_end = end
        elif end >= data_start and end <= (data_start + data_size):
            data_end = end
    ih.padding = 0
    hex_str = ''
    hex_str += bytes_to_hex_str(ih[code_start:code_end].tobinstr(), code_size)
    if (data_end > 0):
        hex_str += bytes_to_hex_str(ih[data_start:data_end].tobinstr(), data_size)
    f_out = open(sys.argv[1].split('.hex')[0] + '.hex', 'w')
    f_out.write(hex_str)
    f_out.close()
    #bytes_to_hex_file(sys.argv[1].split('.')[0] + '_code.hex', ih.tobinstr()[code_start:code_end], code_size)
    #bytes_to_hex_file(sys.argv[1].split('.')[0] + '_data.hex', ih.tobinstr()[data_start:data_end], data_size)
