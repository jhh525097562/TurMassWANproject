import os
import shutil
import sys
from glob import glob

def mycopyfile(srcfile, dstpath):  # 复制函数
    if not os.path.isfile(srcfile):
        print("%s not exist!" % (srcfile))
    else:
        fpath, fname = os.path.split(srcfile)  # 分离文件名和路径
        if not os.path.exists(dstpath):
            os.makedirs(dstpath)  # 创建路径
        shutil.copy(srcfile, dstpath + fname)  # 复制文件
        print("copy %s -> %s" % (srcfile, dstpath + fname))

'''
dst_dir：目的文件夹
copy_dir：复制文件夹
current_path：获取当前文件夹路径，使用相对路径：复制文件夹：current_path + src_dir；目的文件夹：current_path + dst_dir
使用绝对路径则不使用current_path，dst_dir和copy_dir需要补全
'''
dst_dir = []
copy_dir = []  # 复制文件夹
current_path = None

type = sys.argv[1]

dst_dir.append('\\Release\\Scripts\\')
# dst_dir.append('\\Release\\Drivers\\Peripheral\\Phy\\rfu\\inc\\')
# dst_dir.append('\\Release\\Drivers\\Peripheral\\Phy\\bbu\\inc\\')
dst_dir.append('\\Release\\Drivers\\Stubs\\libncrt\\')
dst_dir.append('\\Release\\Drivers\\Stubs\\newlib\\')
dst_dir.append('\\Release\\Tools\\')

copy_dir.append('\\Scripts\\*.exe')
# copy_dir.append('\\Drivers\\Peripheral\\Phy\\rfu\\inc\\*.h') #临时添加，待解耦合之后移除
# copy_dir.append('\\Drivers\\Peripheral\\Phy\\bbu\\inc\\*.h') #临时添加，待解耦合之后移除
copy_dir.append('\\Drivers\\Stubs\\libncrt\\*')
copy_dir.append('\\Drivers\\Stubs\\newlib\\*')
copy_dir.append('\\Tools\\BurnTool_V*.exe')

if type == "MID_P2P" :
    print("type: MID_P2P!")

    dst_dir.append('\\Release\\Drivers\\NMSIS\\Core\\Include\\')
    dst_dir.append('\\Release\\Drivers\\NMSIS\\Device\\TK8620\\Include\\')
    dst_dir.append('\\Release\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\')
    dst_dir.append('\\Release\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\')
    dst_dir.append('\\Release\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\')
    dst_dir.append('\\Release\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\')
    dst_dir.append('\\Release\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\')
    dst_dir.append('\\Release\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\')
    dst_dir.append('\\Release\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\')
    dst_dir.append('\\Release\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\')
    dst_dir.append('\\Release\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\')
    dst_dir.append('\\Release\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\')
    dst_dir.append('\\Release\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\')
    dst_dir.append('\\Release\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\')
    dst_dir.append('\\Release\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\')
    dst_dir.append('\\Release\\Drivers\\Middleware\\')
    dst_dir.append('\\Release\\Drivers\\Middleware\\P2P\\')
    # dst_dir.append('\\Release\\Drivers\\Middleware\\P2P\\burst\\')
    # dst_dir.append('\\Release\\Drivers\\Middleware\\P2P\\mem\\')
    # dst_dir.append('\\Release\\Drivers\\Middleware\\P2P\\slot\\')
    dst_dir.append('\\Release\\Lib\\')

    copy_dir.append('\\Drivers\\NMSIS\\Core\\Include\\*.h')
    copy_dir.append('\\Drivers\\NMSIS\\Device\\TK8620\\Include\\*.h')
    copy_dir.append('\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\eclic_hal.h')
    copy_dir.append('\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\exti_hal.h')
    copy_dir.append('\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\flash_hal.h')
    copy_dir.append('\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\gpio_hal.h')
    copy_dir.append('\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\i2c_hal.h')
    copy_dir.append('\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\misc.h')
    copy_dir.append('\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\pwm_hal.h')
    copy_dir.append('\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\rtc_hal.h')
    copy_dir.append('\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\spi_hal.h')
    copy_dir.append('\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\sysctrl_hal.h')
    copy_dir.append('\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\timer_hal.h')
    copy_dir.append('\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\uart_hal.h')
    copy_dir.append('\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\wdt_hal.h')
    copy_dir.append('\\Drivers\\Middleware\\*.h')
    copy_dir.append('\\Drivers\\Middleware\\p2p\\*.h')
    # copy_dir.append('\\Drivers\\Middleware\\p2p\\burst\\*.h')
    # copy_dir.append('\\Drivers\\Middleware\\p2p\\mem\\*.h')
    # copy_dir.append('\\Drivers\\Middleware\\p2p\\slot\\*.h')
    copy_dir.append('\\Projects\\Library\\Middleware\\P2P\\Debug\\libp2p.a')

    current_path = os.path.abspath(os.path.join(os.getcwd(), "..\\..\\..\\..\\.."))#sys.path[0]  # 获取当前路径

elif type == "Mac":
    print("type: Mac!")

    dst_dir.append('\\Release\\Drivers\\NMSIS\\Core\\Include\\')
    dst_dir.append('\\Release\\Drivers\\NMSIS\\Device\\TK8620\\Include\\')
    dst_dir.append('\\Release\\Drivers\\NMSIS\\Device\\TK8620\\Source\\GCC\\')
    dst_dir.append('\\Release\\Drivers\\NMSIS\\Device\\TK8620\\Source\\')
    dst_dir.append('\\Release\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\')
    dst_dir.append('\\Release\\Drivers\\Peripheral\\StdPeriphDriver\\Source\\')
    dst_dir.append('\\Release\\Drivers\\Common\\tk_printf\\')
    dst_dir.append('\\Release\\Mac\\')
    dst_dir.append('\\Release\\Lib\\')

    copy_dir.append('\\Drivers\\NMSIS\\Core\\Include\\*')
    copy_dir.append('\\Drivers\\NMSIS\\Device\\TK8620\\Include\\*')
    copy_dir.append('\\Drivers\\NMSIS\\Device\\TK8620\\Source\\GCC\\*.S')
    copy_dir.append('\\Drivers\\NMSIS\\Device\\TK8620\\Source\\*.c')
    copy_dir.append('\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\*.h')
    copy_dir.append('\\Drivers\\Peripheral\\StdPeriphDriver\\Source\\*.c')
    copy_dir.append('\\Drivers\\Common\\tk_printf\\*')
    copy_dir.append('\\Mac\\mac_api.h')
    copy_dir.append('\\Projects\\Library\\Mac\\Release\\libmac.a')

    current_path = os.path.abspath(os.path.join(os.getcwd(), "..\\..\\..\\.."))#sys.path[0]  # 获取当前路径
    print(current_path)

elif type == "Phy":
    print("type: Phy!")

    dst_dir.append('\\Release\\Drivers\\NMSIS\\Core\\Include\\')
    dst_dir.append('\\Release\\Drivers\\NMSIS\\Device\\TK8620\\Include\\')
    dst_dir.append('\\Release\\Drivers\\NMSIS\\Device\\TK8620\\Source\\GCC\\')
    dst_dir.append('\\Release\\Drivers\\NMSIS\\Device\\TK8620\\Source\\')
    dst_dir.append('\\Release\\Drivers\\Peripheral\\Phy\\')
    # dst_dir.append('\\Release\\Drivers\\Peripheral\\Phy\\rfu\\inc\\')
    # dst_dir.append('\\Release\\Drivers\\Peripheral\\Phy\\bbu\\inc\\'
    dst_dir.append('\\Release\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\')
    dst_dir.append('\\Release\\Drivers\\Peripheral\\StdPeriphDriver\\Source\\')
    dst_dir.append('\\Release\\Drivers\\Common\\tk_printf\\')
    dst_dir.append('\\Release\\Lib\\')

    copy_dir.append('\\Drivers\\NMSIS\\Core\\Include\\*')
    copy_dir.append('\\Drivers\\NMSIS\\Device\\TK8620\\Include\\*')
    copy_dir.append('\\Drivers\\NMSIS\\Device\\TK8620\\Source\\GCC\\*.S')
    copy_dir.append('\\Drivers\\NMSIS\\Device\\TK8620\\Source\\*.c')
    copy_dir.append('\\Drivers\\Peripheral\\Phy\\tk86xx_api.h')
    # copy_dir.append('\\Drivers\\Peripheral\\Phy\\rfu\\inc\\*.h')
    # copy_dir.append('\\Drivers\\Peripheral\\Phy\\bbu\\inc\\*.h')
    copy_dir.append('\\Drivers\\Peripheral\\StdPeriphDriver\\Include\\*.h')
    copy_dir.append('\\Drivers\\Peripheral\\StdPeriphDriver\\Source\\*.c')
    copy_dir.append('\\Drivers\\Common\\tk_printf\\*')
    copy_dir.append('\\Projects\\Library\\Phy\\Release\\libtk86xx.a')

    current_path = os.path.abspath(os.path.join(os.getcwd(), "..\\..\\..\\.."))#sys.path[0]  # 获取当前路径
    print(current_path)

else:
    print("type error!")

if os.path.exists(current_path + "\\Release\\"):
	shutil.rmtree(current_path + "\\Release\\")

for i in range(len(copy_dir)):
    src_file_list = glob(current_path + copy_dir[i])  # glob获得路径下所有文件，current_path + src_dir相对路径，只使用src_dir绝对路径
    for srcfile in src_file_list:
        mycopyfile(srcfile, current_path + dst_dir[i])  # 复制文件，current_path + dst_dir相对路径，只使用dst_dir绝对路径
