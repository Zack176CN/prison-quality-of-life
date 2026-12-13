"""Apply gang rules within native eligibility and takeover processing."""

from struct import pack, unpack
from patch_image import near_jump
from ..farm_automation_interval.elapsed import call, branch


def install(image, origin, procedures, strengths):
    # Native task has already checked distance and eligibility. Scale just this
    # frame's increment, before its existing accumulation and join threshold.
    step=0x637546
    stock=bytes.fromhex("f3 0f 59 3d 66 3d 4e 00")
    factor=step+8+unpack("<i",stock[4:])[0]
    def recruit(at):
        code=stock[:4]+pack("<i",factor-at-8)
        code+=bytes.fromhex("83 3d")+pack("<i",strengths-(at+len(code)+7))+b"\0"
        code+=branch(0x84,at+len(code),step+len(stock))
        code+=bytes.fromhex("48 8b 8f 88 00 00 00 0f 28 cf")
        code+=call(at+len(code),origin+procedures["CheatRecruitmentIncrement"])
        code+=bytes.fromhex("0f 28 f8")
        return code+near_jump(at+len(code),step+len(stock))
    gate=image.add_code(recruit,unwind_from=step)
    image.patch(step,stock,near_jump(step,gate).ljust(len(stock),b"\x90"))

    for site, signature, procedure in (
        (0x5B366D, "83 f9 06 75 09 f3 41 0f 59 82 b4 14 00 00 f3 0f 2c c0", "CheatTerritoryStrength"),
        (0x5B3732, "f3 0f 10 4c 37 60", "CheatTerritoryChallenger"),
    ):
        stock = bytes.fromhex(signature)
        target = origin + procedures[procedure]
        image.add_runtime_function(target, origin + procedures[procedure + "End"], unwind_from=site)
        image.patch(site, stock, near_jump(site, target).ljust(len(stock), b"\x90"))
