const fs=require('fs'), assert=require('assert/strict')
const html=fs.readFileSync('tools/playground.html','utf8'),ctx={kxcode:{value:'fn compute(x) => x*x'},kxarg:{value:7},run140:{},answer140:{}}
const compile=require('vm').runInNewContext(html.split('<script>')[1].split('</script>')[0]+'\ncompile140',{document:{getElementById:k=>ctx[k]}})
for(const [source,want] of [['x*x',49n],['-x + 1',-6n],['(x+2)*3',27n],['(x*x+5)%97',54n],['x / 3',2n],['-x*-2',14n],['x + 2147483648',2147483655n]])assert.equal(compile('fn compute(x) => '+source)(7n),want)
assert.throws(()=>compile('fn compute(x) => x; alert(5)'))
assert.throws(()=>compile('fn compute(x) => x/0')(3n))
console.log('Playground tests OK')
