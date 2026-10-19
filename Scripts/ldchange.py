import re
import shutil
import argparse

# 常量定义
ILM_FLASH_SIZE_LIMIT = 0x22800  # 138K

# 直接在脚本内定义需要放入 .code_backup 的文件列表
backup_files = ['rfu_func', 'rfu_top', 'rfu_trx']

def parse_ld_file(ld_file_path):
    with open(ld_file_path, 'r', encoding='utf-8') as ld_file:
        ld_content = ld_file.read()

    ilm_flash_size_match = re.search(r'__ILM_FLASH_SIZE\s*=\s*(0x[0-9A-Fa-f]+);?', ld_content)
    if ilm_flash_size_match:
        ilm_flash_size = int(ilm_flash_size_match.group(1), 16)
        print(f"解析到的 __ILM_FLASH_SIZE: {ilm_flash_size} (十六进制: {ilm_flash_size_match.group(1)})")
    else:
        raise ValueError("无法在链接脚本中找到 __ILM_FLASH_SIZE")

    return ilm_flash_size, ilm_flash_size > ILM_FLASH_SIZE_LIMIT

def modify_ld_script(ld_file_path):
    ilm_flash_size, split_flash = parse_ld_file(ld_file_path)
    print(f"ILM Flash Size: {ilm_flash_size}, 是否分段: {split_flash}")

    backup_path = ld_file_path + ".bak"
    shutil.copy(ld_file_path, backup_path)
    print(f"已备份原始文件至：{backup_path}")

    with open(ld_file_path, 'r', encoding='utf-8') as ld_file:
        ld_content = ld_file.read()

    # 先操作 .text 段
    if split_flash:  # 当 ILM_FLASH_SIZE > 138K
        # 删除 .text 段中的 *(.code_backup)
        ld_content = re.sub(r'\s*\*\(\.code_backup\)\s*?', '', ld_content)
    else:  # 当 ILM_FLASH_SIZE <= 138K
        # 检查 .text 段中是否已有 *(.code_backup)，若没有则插入
        text_match = re.search(r'\.text\s*:\s*\{[\s\S]*?\*\(\.code_backup\)', ld_content)
        if not text_match:
            #print(".text 段中未找到 *(.code_backup)，正在插入")
            ld_content = re.sub(r'(\.text\s*:\s*\{)', r'\1\n    *(.code_backup)', ld_content)

    # 修改 .code_backup 段
    if split_flash:  # 当 ILM_FLASH_SIZE > 138K
        new_code_backup_content = '''/****code_backup****/
  .code_backup :
  {
    *(.text .text.*)
  } >ilm_flash2 AT>ilm_flash2'''
        code_backup_placeholder_exists = '/****code_backup****/' in ld_content
        code_backup_defined = re.search(r'\.code_backup\s*:\s*\{[\s\S]*?\}\s*>ilm_flash2\s*AT\s*>ilm_flash2', ld_content, flags=re.DOTALL)

        if code_backup_placeholder_exists and not code_backup_defined:
            #print("检测到 /****code_backup****/ 存在但 .code_backup 段未定义，正在插入定义")
            # 使用 re.sub 精确替换，避免插入额外空行
            ld_content = re.sub(r'(/\*{4}code_backup\*{4}/)', new_code_backup_content, ld_content, count=1)
        else:
            print("DO Nothing")

    else:  # 当 ILM_FLASH_SIZE <= 138K
        print("ILM_FLASH_SIZE <= 138K，将所有 .code_backup 段和 /****code_backup****/ 替换为 /****code_backup****/")
        # 这里将原来的 .code_backup 段和 /****code_backup****/ 一起替换为 /****code_backup****/
        ld_content = re.sub(
            r'(/\*{4}code_backup\*{4}/[\s\S]*?\.code_backup\s*:\s*\{[\s\S]*?\}\s*>ilm_flash2\s*AT\s*>ilm_flash2)', 
            '/****code_backup****/', 
            ld_content, 
            flags=re.DOTALL
        )

    # .ram_code 段修改
    ram_code_match = re.search(r'(\.ram_code\s*:\s*\{[\s\S]*?\})\s*>ilm_ram\s*AT\s*>(ilm_flash|ilm_flash2)', ld_content, flags=re.DOTALL)
    if ram_code_match:
        ram_code_target = ">ilm_ram AT>ilm_flash" if ilm_flash_size <= ILM_FLASH_SIZE_LIMIT else ">ilm_ram AT>ilm_flash2"
        ld_content = re.sub(
            r'(\.ram_code\s*:\s*\{[\s\S]*?\})\s*>ilm_ram\s*AT\s*>(ilm_flash2?)',
            f'\\1 {ram_code_target}',
            ld_content, flags=re.DOTALL
        )
    else:
        print("未匹配到 .ram_code 段内容")

    # 修改 .ibvalign 段的目标地址
    ibvalign_match = re.search(r'(\.ibvalign\s*:\s*\{[\s\S]*?\})\s*>ilm_ram\s*AT\s*>(ilm_flash|ilm_flash2)', ld_content, flags=re.DOTALL)
    if ibvalign_match:
        ibvalign_target = ">ilm_ram AT>ilm_flash" if ilm_flash_size <= ILM_FLASH_SIZE_LIMIT else ">ilm_ram AT>ilm_flash2"
        ld_content = re.sub(
            r'(\.ibvalign\s*:\s*\{[\s\S]*?\})\s*>ilm_ram\s*AT\s*>(ilm_flash2?)',
            f'\\1 {ibvalign_target}',
            ld_content, flags=re.DOTALL
        )
    else:
        print("未匹配到 .ibvalign 段内容")

    # 写入修改后的内容
    with open(ld_file_path, 'w', encoding='utf-8') as ld_file:
        ld_file.write(ld_content)
    print(f"链接脚本已修改并保存：{ld_file_path}")

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="修改链接脚本文件")
    parser.add_argument("ld_file_path", type=str, help="原始 ld 文件路径")

    args = parser.parse_args()

    try:
        modify_ld_script(args.ld_file_path)
    except Exception as e:
        print(f"修改链接脚本时出错：{e}")
