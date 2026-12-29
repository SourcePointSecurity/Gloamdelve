'use strict';
(() => {
  const search = document.getElementById('lookup');
  const list = document.getElementById('results');
  const normalize = s => s.toLowerCase().normalize('NFKD').replace(/['’]/g,'').replace(/[^a-z0-9]+/g,' ').trim();
  const entries = guideIndex.map(([name, type, address]) => {
    const title = normalize(name);
    return {name,type,address,title,text:title+' '+normalize(type)};
  });
  let pos = -1;
  function select(idx) {
    const results = list.querySelectorAll('a');
    if (!results.length) return;
    pos = (idx + results.length) % results.length;
    results.forEach((link,i) => link.setAttribute('aria-selected',String(pos === i)));
    search.setAttribute('aria-activedescendant',results[pos].id);
    results[pos].scrollIntoView({block:'nearest'});
  }
  function close() {
    pos = -1;
    search.setAttribute('aria-expanded','false');
    search.removeAttribute('aria-activedescendant');
    list.hidden = true;
  }
  function populate() {
    close();
    list.replaceChildren();
    const value = normalize(search.value);
    if (!value) return;
    const words = value.split(' ');
    const matches = entries.filter(item => words.every(w => item.text.includes(w)));
    const rank = x => x.title === value ? 0 : x.title.startsWith(value) ? 1 : x.title.includes(value) ? 2 : 3;
    const shown = matches.sort((a,b) => rank(a)-rank(b) || a.title.length-b.title.length).slice(0,20);
    shown.forEach(({name,type,address},i) => {
      const link = document.createElement('a');
      link.id = 'hit-'+i;
      link.setAttribute('role','option');
      link.href = document.body.dataset.root + address;
      const detail = document.createElement('small');
      detail.textContent = type;
      link.append(name,detail);
      list.append(link);
    });
    if (!shown.length) {
      const p = document.createElement('p');
      p.textContent = 'No match. Try a class or a shorter name.';
      list.append(p);
    }
    list.hidden = false;
    search.setAttribute('aria-expanded','true');
  }
  search.addEventListener('input',populate);
  search.addEventListener('focus',populate);
  search.addEventListener('keydown',e => {
    if (e.key === 'Escape') { e.preventDefault(); close(); }
    if (e.key === 'Enter' && !list.hidden) {
      e.preventDefault();
      list.querySelectorAll('a')[Math.max(pos,0)]?.click();
    }
    if (['ArrowDown','ArrowUp'].includes(e.key)) {
      e.preventDefault();
      if (list.hidden) populate();
      select(e.key==='ArrowDown' ? pos+1 : (pos<0 ? -1 : pos-1));
    }
  });
  document.addEventListener('keydown',e => {
    if (e.key==='/' && !e.altKey && !e.metaKey && !e.ctrlKey && e.target!==search) {
      e.preventDefault(); search.focus(); search.select();
    }
  });
  list.addEventListener('click',close);
  document.addEventListener('click',e => {if (!e.target.closest('.search')) close()});
  document.addEventListener('focusin',e => {if (!e.target.closest('.search')) close()});
  function hints() {
    for (const row of document.querySelectorAll('.scroll')) {
      if (row.scrollWidth > row.clientWidth + 2) row.dataset.hint='Scroll across for more →';
      else delete row.dataset.hint;
    }
  }
  function followTarget() {
    const row = document.getElementById(location.hash.slice(1));
    if (row && row.closest('details')) row.closest('details').open = true;
  }
  addEventListener('hashchange',followTarget);
  followTarget();
  addEventListener('resize',hints);
  addEventListener('load',hints);
  addEventListener('beforeprint',()=>document.querySelectorAll('details').forEach(d=>{ d.open=true }));
  hints();
})();
