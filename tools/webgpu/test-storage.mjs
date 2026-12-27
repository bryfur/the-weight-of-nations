// Exercise the page's preRun callback without needing a GPU or a real save database.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import vm from 'node:vm';

const html = readFileSync(new URL('../../web/index.html', import.meta.url), 'utf8');
const script = html.split('<script>')[1].split('</script>')[0];
for (const failure of ['mount', 'sync', null]) {
    const word = {classList: {toggle() {}}};
    let requests = 0, pending = 0;
    let downloaded;
    const context = {
        Blob, URL: {createObjectURL: blob => { assert.equal(blob.size, 3); return 'blob:test'; }, revokeObjectURL() {}},
        setTimeout: fn => fn(),
        window: {}, self: {}, location: {search: ''}, addEventListener() {},
        document: {createElement: () => ({click() { downloaded = this.download; }}), getElementById: id => id === 'word' ? word : {addEventListener() {}}},
        fetch: async () => { ++requests; return {json: async () => []}; }
    };
    vm.runInNewContext(script, context);
    const m = context.Module;
    m.ENV = {};
    m.addRunDependency = () => ++pending;
    m.removeRunDependency = () => --pending;
    m.FS = {
        mkdir() {},
        mount() { if (failure === 'mount') throw new Error('storage unavailable'); },
        syncfs(read, done) {
            assert.equal(read, true);
            done(failure === 'sync' ? new Error('storage unavailable') : null);
        }
    };
    m.preRun[0](m);
    await new Promise(resolve => setImmediate(resolve));
    assert.equal(requests, failure ? 0 : 1);
    assert.equal(pending, failure ? 1 : 0);
    if (failure) assert.match(word.textContent, /Saved wars could not be restored.*\nstorage unavailable/);
    else {
        assert.equal(m.ENV.WW2_SAVES, '/saves');
        context.exportSave({
            readdir: () => ['old.war', 'current.war', 'next.war.new', 'settings.txt'],
            stat: path => ({mtime: path === '/saves/old.war' ? 1 : 2}),
            readFile: path => { assert.equal(path, '/saves/current.war'); return new Uint8Array([1, 2, 3]); }
        });
        assert.equal(downloaded, 'current.war');
    }
}
