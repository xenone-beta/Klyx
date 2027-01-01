const cp = require('node:child_process')
const path = require('node:path')
const cwd = path.resolve(__dirname, '../..')
cp.execFileSync('python3',['Source/manual/build.py'], {cwd, stdio:'inherit'})
