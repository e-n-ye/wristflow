"""首版结构方案乙：尺寸、叠层和平面间距。只用标准库。

坐标从手表正面看：+X 右、+Y 表带上端；Z 从表圈向手腕为正。单位 mm。
屏背照片里屏尾插头一端在上时，到玻璃左边 = 17.54 - X，到玻璃上边 = 20.71 - Y。
"""
import math

# 用户 2026-12-12 卡尺实测；圆角由照片轮廓拟合并与实测对角核对
GLASS = (35.08, 41.42, 8.8)
SCREEN = dict(空白=2.50, 排线=2.84, 棕胶带=2.98, 元件区=3.53, 鼓包=3.34)
CELL = (30.75, 29.66, 5.08)
SPEAKER = (15.17, 10.50, 4.97)      # 高度含泡棉，本体 4.71
MOTOR = (9.98, 3.20)                # 高度含背胶，本体 2.80
# 规格或既有实测
MODULE = (18.0, 27.9, 3.10)
MATED = 0.96                        # 屏座扣合后的硬叠高，不含插头背面泡棉
PCB_T = 0.80
# 设计假设
CASE, WALL, BOARD_GAP = (41.1, 47.5), 1.5, 0.4
MARGIN = dict(表圈高出玻璃=.15, 屏与模组间隙=.30, 装配=.20, 电池鼓胀=.50, 绝缘=.10, 电池胶=.10, 触点余量=.20, 后盖=1.00)

R_CASE = GLASS[2] + (CASE[0] - GLASS[0]) / 2
CAVITY = (CASE[0] - 2 * WALL, CASE[1] - 2 * WALL, R_CASE - WALL)
BOARD = tuple(v - 2 * BOARD_GAP for v in CAVITY[:2]) + (CAVITY[2] - BOARD_GAP,)


def box(cx, cy, w, h):
    return cx - w / 2, cx + w / 2, cy - h / 2, cy + h / 2


MODULE_BOX = (-9.3, 8.7, -21.4, 6.5)
CELL_BOX = box(0, -4.75, *CELL[:2])
SPEAKER_BOX = box(.9, 16.45, *SPEAKER[:2])
MOTOR_AT = (-12.3, 15.5)
SOCKET = box(-9.4, 14.9, 3.4, 7.8)
SLOT = box(-2.7, 14.8, 3.0, 9.0)
CELL_SOCKET = box(-14.25, 13.35, 5.4, 4.835)
# 屏背高点，由校正照片读出，误差约 ±0.3
HIGH = dict(元件区=(-16.8, -10.0, -13.2, -4.0), 鼓包=(-16.6, -10.0, 8.4, 13.2))


def signed(x, y, shape):
    w, h, r = shape
    dx, dy = abs(x) - (w / 2 - r), abs(y) - (h / 2 - r)
    return math.hypot(max(dx, 0), max(dy, 0)) + min(max(dx, dy), 0) - r


def inset(b, shape):
    return -max(signed(x, y, shape) for x in b[:2] for y in b[2:])


def gap(a, b):
    return math.hypot(max(a[0] - b[1], b[0] - a[1], 0), max(a[2] - b[3], b[2] - a[3], 0))


def thickness(rear):
    """rear 为电池投影内板背器件的最大高度。"""
    return SCREEN['棕胶带'] + MODULE[2] + PCB_T + CELL[2] + rear + sum(MARGIN.values())


def bay(rear=0):
    """电池投影外，主板背面到后盖内面的高度。"""
    return rear + CELL[2] + sum(MARGIN[k] for k in ('装配', '电池鼓胀', '绝缘', '电池胶', '触点余量'))


def main():
    r = MOTOR[0] / 2
    report = {
        '总厚，板背清空': thickness(0),
        '总厚，板背留 0.55 高的小件': thickness(.55),
        '马达上方净高': bay() - MOTOR[1],
        '马达上方扣除屏座后': bay() - MOTOR[1] - MATED,
        '喇叭上方净高': bay() - SPEAKER[2],
        '元件区下方的板面净高': SCREEN['棕胶带'] + MARGIN['屏与模组间隙'] + MODULE[2] - SCREEN['元件区'],
        '模组到元件区': gap(MODULE_BOX, HIGH['元件区']),
        '模组到鼓包': gap(MODULE_BOX, HIGH['鼓包']),
        '模组到板边': inset(MODULE_BOX, BOARD),
        '开槽到板边': inset(SLOT, BOARD),
        '屏座到电池座': gap(SOCKET, CELL_SOCKET),
        '电池座到板边': inset(CELL_SOCKET, BOARD),
        '电池到内腔': inset(CELL_BOX, CAVITY),
        '马达到内腔': -signed(*MOTOR_AT, CAVITY) - r,
        '喇叭到内腔': inset(SPEAKER_BOX, CAVITY),
        '马达到喇叭': SPEAKER_BOX[0] - MOTOR_AT[0] - r,
        '马达到电池': MOTOR_AT[1] - r - CELL_BOX[3],
        '喇叭到电池': gap(SPEAKER_BOX, CELL_BOX),
    }
    print('外壳 %.1f x %.1f R%.2f；内腔 %.1f x %.1f R%.2f；主板 %.1f x %.1f R%.2f' % (*CASE, R_CASE, *CAVITY, *BOARD))
    for name, value in report.items():
        print(f'{name}\t{value:.2f}')
    assert all(v > 0 for v in report.values()), '有零件重叠或高度不足'


if __name__ == '__main__':
    main()
