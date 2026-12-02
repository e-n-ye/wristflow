// Import only a prepared archive into an already existing local destination folder.
const { archive, projectFolder } = __CLI__.args;
const title = 'WristFlow-B-R2-原理图起点';
if (!archive.endsWith(`/${title}.epro`)) throw Error('导入源文件名不符');
if (await eda.sys_FileSystem.existsPathInFileSystem(`${projectFolder}/${title}.eprj2`)) {
    throw Error('目的工程已存在，请指定新的本机目录');
}
const file = await eda.sys_FileSystem.readFileFromFileSystem(archive);
if (!file?.size) throw Error('无法读取导入源');
const result = await eda.sys_FileManager.importProjectByProjectFile(file, 'JLCEDA Pro',
    { importOption: 'ImportDocument' },
    { operation: 'Offline Client Local Path', folderPath: projectFolder, fileFormat: 'EPRJ2' });
if (result?.friendlyName !== title || !result.uuid) throw Error('导入工程名不符');
return result.uuid;
