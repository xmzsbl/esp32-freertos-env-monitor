"""结构回归：检查依赖边界；不能替代实板回归。"""
from pathlib import Path
# __file__ 是本脚本路径；parents[1] 从 tests 返回 desktop-temp-humidity-monitor 工程根目录。
p = Path(__file__).resolve().parents[1]
# 硬件、总线、任务、队列模块都应有声明头文件与实现文件。
for name in ['sht31','oled','button','buzzer','app_queues','app_tasks','i2c_bus']:
    assert (p / (name+'.h')).is_file(), name+' header missing'
    assert (p / (name+'.cpp')).is_file(), name+' implementation missing'
# 主入口只组合模块，不直接操作总线或队列底层接口。
ino=(p/'desktop-temp-humidity-monitor.ino').read_text(encoding='utf-8')
assert 'xQueue' not in ino and 'Wire.' not in ino
# 简单文本检查，不是 C++ 语法分析器：注释里出现被查关键字也会被命中。
for f in p.glob('*.cpp'):
    s=f.read_text(encoding='utf-8')
    if f.name!='app_queues.cpp':
        assert 'xQueue' not in s, f'{f.name} bypasses queue interface'
# 公共头文件不能暴露原始队列句柄类型，调用者只使用类型化消息接口。
assert 'QueueHandle_t' not in (p/'app_queues.h').read_text(encoding='utf-8')
print('PASS: hardware modules / private queues / thin entry point')
