"""把嘉立创 V3 归档中的后盖柔板及其工程库合并到同名起点工程。"""

import argparse
from hashlib import sha256
import json
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

from generate import BOARDS, REAR


def documents(text):
    result = []
    for line in text.split("\n"):
        if not line.strip():
            continue
        header, body = line.removesuffix("|").split("||", 1)
        record = json.loads(header)
        if record["type"] == "DOCHEAD":
            doc = json.loads(body)
            result.append((doc["docType"], doc["uuid"], []))
        result[-1][2].append(line)
    return result


def pcb_title(lines):
    for line in lines:
        header, body = line.removesuffix("|").split("||", 1)
        if json.loads(header)["type"] == "META":
            return json.loads(body)["title"]
    raise ValueError("PCB 缺少文档名")


def archive_document(archive):
    member, = [name for name in archive.namelist() if name.endswith(".epru")]
    return member, documents(archive.read(member).decode("utf-8-sig"))


def merge(args):
    with ZipFile(args.base) as base, ZipFile(args.rear) as rear:
        if json.loads(base.read("project2.json"))["title"] != "WristFlow-B-R2-起点":
            raise ValueError("基础归档不是 B-R2 起点工程")
        member, base_docs = archive_document(base)
        _, rear_docs = archive_document(rear)
        if sorted(pcb_title(lines) for kind, _, lines in base_docs if kind == "PCB") != sorted(BOARDS):
            raise ValueError("基础归档的四板名称不符")
        imported, = [lines for kind, _, lines in rear_docs if kind == "PCB"]
        if pcb_title(imported) != REAR:
            raise ValueError("中转工程 PCB 不是后盖柔板")
        _, target_id, target = next(doc for doc in base_docs if doc[0] == "PCB" and pcb_title(doc[2]) == REAR)
        library = [doc for doc in rear_docs if doc[0] in {"FOOTPRINT", "DEVICE"}]
        if sorted(kind for kind, _, _ in library) != ["DEVICE"] * 6 + ["FOOTPRINT"] * 6:
            raise ValueError("中转工程柔板的封装或器件库数量不符")
        # 按新命名空间重映射导入器生成的库 ID，避免与其余三板的同号库冲突。
        ids = {uuid: sha256(f"{REAR}:{target_id}:{uuid}".encode()).hexdigest()[:16]
               for _, uuid, _ in library}
        if (len(ids) != len(library) or len(set(ids.values())) != len(library)
                or set(ids.values()).intersection(uuid for _, uuid, _ in base_docs)):
            raise ValueError("工程库 ID 冲突")
        fragments = ["\n".join(lines) for _, _, lines in library]
        fragments.append("\n".join(imported[1:]))
        translated = []
        for fragment in fragments:
            for old, new in ids.items():
                fragment = fragment.replace(old, new)
            translated.append(fragment)
        *library_source, pcb_source = translated
        combined = list(library_source)
        for kind, uuid, lines in base_docs:
            if kind == "PCB" and uuid == target_id:
                combined.append(target[0] + "\n" + pcb_source)
            else:
                combined.append("\n".join(lines))
        with ZipFile(args.out, "x", ZIP_DEFLATED) as output:
            for file in base.infolist():
                if file.filename == f"IMAGE/{target_id}.webp":
                    continue
                data = ("\n".join(combined) + "\n").encode("utf-8") if file.filename == member else base.read(file)
                output.writestr(file, data)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base", type=Path, required=True, help="起点工程导出的 V3 EPRO2")
    parser.add_argument("--rear", type=Path, required=True, help="柔板中转工程导出的 V3 EPRO2")
    parser.add_argument("--out", type=Path, required=True, help="尚不存在的合并 EPRO2 路径")
    merge(parser.parse_args())
