// 通过嘉立创官方 CLI 修复 KiCad 导入未保留的锁定属性，并导出归档。
const { projectName, expected, archivePath } = __CLI__.args;
const project = await eda.dmt_Project.getCurrentProjectInfo();
if (project?.friendlyName !== projectName || projectName !== "WristFlow-B-R2-起点") {
    throw Error("当前工程不是独立的 B-R2 起点工程");
}

const boards = await eda.dmt_Pcb.getAllPcbsInfo();
if (JSON.stringify(boards.map(board => board.name).sort()) !==
    JSON.stringify(Object.keys(expected).sort())) {
    throw Error("工程内四个 PCB 文档与 KiCad 回读清单不符");
}

function parseBoard(source) {
    let docType;
    return source.split("\n").filter(Boolean).map(line => {
        const separator = line.indexOf("||");
        const header = JSON.parse(line.slice(0, separator));
        const body = JSON.parse(line.slice(separator + 2).replace(/\|$/, ""));
        if (header.type === "DOCHEAD") docType = body.docType;
        return { line, header, body, isBoard: docType === "PCB" };
    });
}

function targets(rows, locks) {
    const refs = new Map(rows.filter(({ isBoard, header, body }) =>
        isBoard && header.type === "ATTR" && body.key === "Designator"
    ).map(({ body }) => [body.parentId, body.value]));
    const parts = rows.filter(({ isBoard, header }) => isBoard && header.type === "COMPONENT");
    if (JSON.stringify(parts.map(({ header }) => refs.get(header.id)).sort()) !==
        JSON.stringify(Object.keys(locks).sort())) {
        throw Error("导入位号与 KiCad 回读清单不符");
    }
    const changes = new Map(parts.map(row => [row.header.id, locks[refs.get(row.header.id)]]));
    for (const { isBoard, header, body } of rows) {
        if (!isBoard) continue;
        if ((header.type === "POLY" && body.layerId === 11) ||
            (header.type === "FILL" && body.layerId === 12) ||
            ["REGION", "STRING"].includes(header.type)) {
            changes.set(header.id, true);
        }
    }
    return changes;
}

const report = {};
for (const board of boards) {
    const tab = await eda.dmt_EditorControl.openDocument(board.uuid);
    if (!tab || !await eda.dmt_EditorControl.waitForDocumentReady(tab, 10000) ||
        (await eda.dmt_Pcb.getCurrentPcbInfo())?.uuid !== board.uuid) {
        throw Error(`无法激活 ${board.name}`);
    }
    const rows = parseBoard(await eda.sys_FileManager.getDocumentSource());
    const changes = targets(rows, expected[board.name]);
    let changed = false;
    const source = rows.map(({ line, isBoard, header, body }) => {
        if (!isBoard || !changes.has(header.id) || body.locked === changes.get(header.id)) return line;
        changed = true;
        body.locked = changes.get(header.id);
        return `${JSON.stringify(header)}||${JSON.stringify(body)}|`;
    }).join("\n") + "\n";
    if (changed && (!await eda.sys_FileManager.setDocumentSource(source) || !await eda.pcb_Document.save())) {
        throw Error(`锁定或保存失败 ${board.name}`);
    }
    const reopened = parseBoard(await eda.sys_FileManager.getDocumentSource());
    let checked = 0;
    for (const { isBoard, header, body } of reopened) {
        if (!isBoard || !changes.has(header.id)) continue;
        if (body.locked !== changes.get(header.id)) throw Error(`锁定回读不符 ${board.name}`);
        checked++;
    }
    if (checked !== changes.size) throw Error(`锁定回读缺少图元 ${board.name}`);
    report[board.name] = checked;
}

const archive = await eda.sys_FileManager.getProjectFile(projectName, undefined, "epro");
if (!archive || !await eda.sys_FileSystem.saveFileToFileSystem(archivePath, archive)) {
    throw Error("无法保存嘉立创 EPRO 归档");
}
return { boards: report, archiveBytes: archive.size };
