// oyunlar.h -> JavaScript -> kovboy-arcade-simulasyon.html
// Kullanim: node firmware/simulasyon/derle.mjs
import fs from 'node:fs';
const here = new URL('./', import.meta.url);
const T = '(?:const char\\*|uint8_t|int|float|bool)';
export function toJs(src) {
  const strs = [];
  let s = src.replace(/\/\/.*$/gm, '');
  s = s.replace(/"([^"]*)"(\s*"[^"]*")*/g, m => { strs.push([...m.matchAll(/"([^"]*)"/g)].map(x => x[1]).join('')); return `@${strs.length - 1}@`; });
  s = s.replace(/#pragma once/, '').replace(/namespace ka \{/, '').replace(/\}\s*$/, '');
  const arr = { int: 'Int32Array', float: 'Float32Array', uint8_t: 'Uint8Array' };
  // fonksiyonlar: tam sayi parametreler C++'taki gibi kirpilir
  s = s.replace(new RegExp(`static (?:void|${T}) (\\w+)\\(([^)]*)\\) \\{`, 'g'), (_, n, a) => {
    const ps = a.trim() ? a.split(',').map(p => p.trim().match(/^(.*?)\s*(\w+)$/)) : [];
    const cut = ps.filter(p => p[1] === 'int').map(p => `${p[2]}=Math.trunc(${p[2]});`).join('');
    return `function ${n}(${ps.map(p => p[2]).join(',')}) {${cut}`;
  });
  s = s.replace(new RegExp(`(?:static )?(?:const )?(${T}) (\\w+)\\[(\\w*)\\]( = \\{([^}]*)\\})?;`, 'g'), (_, t, n, size, init, body) => {
    t = t.replace('const ', '');
    if (init) return arr[t] ? `const ${n} = ${arr[t]}.from([${body}]);` : `const ${n} = [${body}];`;
    return arr[t] ? `const ${n} = new ${arr[t]}(${size});` : `const ${n} = new Array(${size}).fill(false);`;
  });
  s = s.replace(new RegExp(`\\b(?:static )?(?:const )?${T} (?=\\w+ =)`, 'g'), 'let ');
  s = s.replace(/@(\d+)@/g, (_, i) => JSON.stringify(strs[i]));
  if (/\bstatic\b|\bint \w|\bfloat \w|\bbool \w/.test(s.replace(/"[^"]*"/g, ''))) throw new Error('cevrilemeyen satir: ' + s.split('\n').find(l => /\bstatic\b|\bint \w|\bfloat \w|\bbool \w/.test(l)));
  return s;
}
export const HAL = `
const toInt = Math.trunc, idiv = (a, b) => Math.trunc(a / b);
const sinf = Math.sin, cosf = Math.cos, floorf = Math.floor;
const rnd = n => n > 0 ? Math.floor(Math.random() * n) : 0;
const chr = (s, i) => i < s.length ? s.charCodeAt(i) : 0;
`;
const js = toJs(fs.readFileSync(new URL('../KovboyArcade/oyunlar.h', here), 'utf8'));
export const code = HAL + js;
const html = fs.readFileSync(new URL('sablon.html', here), 'utf8').replace('/*OYUNLAR*/', () => code);
fs.writeFileSync(new URL('kovboy-arcade-simulasyon.html', here), html);
console.log('tamam: kovboy-arcade-simulasyon.html', html.length, 'bayt');
