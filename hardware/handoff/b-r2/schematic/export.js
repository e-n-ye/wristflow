// Run through the EasyEDA Pro CLI in a session dedicated to this project.
const { out, projectUuid, exportArchive = true, pages = [], checks = true } = __CLI__.args;
const title = 'WristFlow-B-R2-原理图起点';
const project = await eda.dmt_Project.getCurrentProjectInfo();
if (project?.friendlyName !== title || project.uuid !== projectUuid ||
    (await eda.dmt_Pcb.getAllPcbsInfo()).length) {
    throw Error('当前会话不是本次的独立纯原理图工程');
}
const schematics = await eda.dmt_Schematic.getAllSchematicsInfo();
if (schematics.length !== 4 || schematics.reduce((sum, s) => sum + s.page.length, 0) !== 11) {
    throw Error('应有四份原理图共 11 页');
}
async function save(name, file) {
    if (!file?.size || !await eda.sys_FileSystem.saveFileToFileSystem(`${out}/${name}`, file)) {
        throw Error(`导出失败 ${name}`);
    }
}
if (exportArchive) {
    await save(`${title}.epro`, await eda.sys_FileManager.getProjectFile(title, undefined, 'epro'));
}
const rules = {};
const files = [];
for (const schematic of schematics) {
    const selected = schematic.page.filter(p => pages.includes(p.name));
    for (const page of selected) {
        const tab = await eda.dmt_EditorControl.openDocument(page.uuid);
        if (!tab || !await eda.dmt_EditorControl.waitForDocumentReady(tab, 15000)) {
            throw Error(`图页未就绪 ${page.name}`);
        }
        if (checks && !(schematic.name in rules)) {
            const violations = await eda.sch_Drc.check(true, false, true);
            if (!Array.isArray(violations)) throw Error('未返回 ERC 明细');
            rules[schematic.name] = violations;
            await save(`erc/${schematic.name}.json`, new File(
                [JSON.stringify(violations, null, 2)], 'erc.json', { type: 'application/json' }));
        }
        for (const type of ['PNG', 'PDF']) {
            const file = await eda.sch_ManufactureData.getExportDocumentFile(
                page.name, type, undefined, 'Current Schematic Page');
            const extension = type.toLowerCase();
            const name = `${extension}/${page.name}.${extension}`;
            await save(name, file);
            files.push(name);
        }
    }
}
return { files, rules: Object.fromEntries(Object.entries(rules).map(([name, list]) => [name, list.length])) };
