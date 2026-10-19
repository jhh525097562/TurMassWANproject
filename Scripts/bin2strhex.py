import os,sys


def read_bytes_to_dat(filename):
    try:
        print(filename)
        data = ''
        with open(filename, mode='rb') as f:
            data = f.read()
    finally:
        return data


def bytes_to_hex_file(hex_path, b_stream, width):
    print(hex_path)
    out_len = 0
    str = ''
    f_out = open(hex_path, 'w')
    dividend = width
    remainder = len(b_stream) % dividend
    pad = dividend - remainder
    for i in range(0, len(b_stream) + pad, 1):
        if i < len(b_stream):
            x = b_stream[i]
        else:
            x = 0
        str = '%02X' % x + str
        out_len = out_len + 1
        if out_len % dividend == 0:
            str = str + '\n'
            f_out.write(str)
            str = ''
    f_out.close()


bytes_to_hex_file(sys.argv[1].split('.')[0] + '.hex', read_bytes_to_dat(sys.argv[1]), 4)