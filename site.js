'use strict';

// Native anchors and a single video element keep the page usable as a local file too.
(() => {
  const byId = id => document.getElementById(id);
  const player = byId('player');
  const save = byId('save-film');
  const films = {
    gameplay: 'From sunken ruins to boss fights. Pause to explore a region or look up a boss.',
    heroes: 'Meet all 60 classes and see their starting weapons in motion. Pause on a hero to open their profile.',
    spells: 'See ten elements in action. Pause on a skill to inspect both of its upgrade paths.'
  };
  const playlist = Array.from(document.querySelectorAll('.playlist > a'));
  let selected = 'gameplay';

  function sceneFromHash() {
    const scene = /^#watch-(gameplay|heroes|spells)-(\d{1,4})$/.exec(location.hash);
    return scene && chapters[scene[1]].some(c => c[0] === Number(scene[2])) ? scene : null;
  }
  function showFilm() {
    const scene = sceneFromHash();
    const id = scene ? scene[1] : location.hash.slice(1);
    const choice = playlist.find(entry => entry.hash === '#' + id);
    if (!choice) {
      ++lastCue;
      if (!player.paused) player.pause();
      return;
    }
    if (selected === id) return;
    ++lastCue;
    selected = id;
    byId('film-hero').hidden = true;
    const title = choice.querySelector('b').textContent;
    playlist.forEach(entry => entry.removeAttribute('aria-current'));
    choice.setAttribute('aria-current', 'true');
    player.pause();
    player.preload = 'none';
    player.setAttribute('aria-label', title);
    player.poster = 'films/' + id + '.jpg';
    player.src = 'films/' + id + '.mp4';
    player.load();
    save.href = player.src;
    const stem = id.charAt(0).toUpperCase() + id.slice(1);
    byId('save-master').href = 'https://github.com/SourcePointSecurity/Gloamdelve/releases/download/v2.0/Gloamdelve-2.0-' + stem + '.mp4';
    save.download = 'Gloamdelve - ' + title + '.mp4';
    byId('film-description').textContent = films[id];
    listScenes();
  }
  window.addEventListener('hashchange', showFilm);
  const { heroes, weapons, reactions, regions, bosses, monsters } = guideData;

  function node(tag, ...parts) {
    const result = document.createElement(tag);
    result.append(...parts);
    return result;
  }
  const label = (key, value) => node('p', node('strong', key + '  '), value);
  const count = (index, total) => String(index + 1).padStart(2, '0') + ' / ' + total;

  function fill(select, items, name = item => item.name) {
    select.replaceChildren(...items.map((item, index) => new Option(name(item, index), item.id)));
  }

  for (const arrow of document.querySelectorAll('[data-step]')) {
    arrow.addEventListener('click', () => {
      const select = arrow.parentElement.querySelector('select');
      select.selectedIndex = (select.selectedIndex + Number(arrow.dataset.step) + select.length) % select.length;
      select.dispatchEvent(new Event('change'));
    });
  }

  const classPicker = byId('class-picker');
  const weaponPicker = byId('weapon-picker');
  const skillList = byId('skill-list');
  const activeClass = () => heroes[classPicker.selectedIndex];
  const skillLabel = s => s.level === '1' ? s.button : 'Lv ' + s.level;
  let selectedSkill = 0;

  function showSkill(index) {
    const s = activeClass().skills[index];
    selectedSkill = index;
    byId('build-skills').href = 'book/FIELD_GUIDE.html#' + activeClass().id + '/Skill/' + s.id;
    Array.from(skillList.children).forEach((item, i) => {
      item.setAttribute('aria-pressed', i === index ? 'true' : 'false');
    });
    const type = s.hits === '1' ? s.opening : 'Utility';
    const binding = s.level === '1' ? s.button : 'Learn at level ' + s.level;
    const readout = byId('skill-readout');
    readout.replaceChildren(
      node('h4', s.name, node('small', type + '  ·  ' + binding)),
      node('p', s.effect)
    );
    if (s.ranked !== s.opening) {
      const early = s.third ? 'Every third strike deals ' + s.ranked + '. ' : '';
      readout.append(node('p', early + 'From rank 5, every hit deals ' + s.ranked + '.'));
    }
    addFilmLink(readout, 'spells', '#skill-' + s.id, 'Watch ' + s.name + ' in Spellcraft');
    byId('path-info').replaceChildren(
      label('Rank 5', s.rank5),
      label('Rank 10', s.rank10),
      node('p', 'At rank 6 choose one path.'),
      label(s.path1, s.effect1),
      label(s.path2, s.effect2)
    );
  }

  function showWeapon() {
    const w = weapons.find(weapon => weapon.id === weaponPicker.value);
    const starter = w.id === activeClass().weapon;
    byId('weapon-art').src = 'guide/gear/' + w.id + '.webp';
    byId('weapon-kind').textContent = starter ? 'Starting weapon' : 'Weapon preview';
    const match = w.match.trim().split(/\s{2,}/).join('  ·  ');
    byId('weapon-effect').replaceChildren(
      node('p', w.stats),
      label('Basic attack', match)
    );
    if (byId('foe-comparison')) compareWeapon();
  }

  function showHero() {
    const hero = activeClass();
    const image = byId('figure');
    image.src = 'guide/heroes/' + hero.id + '.webp';
    image.alt = hero.name + ' with starting weapon';
    byId('class-index').textContent = count(classPicker.selectedIndex, heroes.length);
    byId('class-name').textContent = hero.name;
    byId('role').textContent = hero.role;
    byId('class-film').href = '#watch-heroes-' + HERO_FRAME[hero.id];
    byId('class-film').textContent = 'See ' + hero.name.replace(/^The /, 'the ') + ' in the film';
    byId('branches').replaceChildren(
      node('span', node('b', 'Gauge'), hero.gauge),
      node('span', node('b', 'Masteries'), [hero.branch1, hero.branch2, hero.branch3].join(' · '))
    );
    const compatible = weapons.filter(w => w.users.includes(classPicker.selectedIndex));
    fill(weaponPicker, compatible, w => w.name + (w.id === hero.weapon ? '  ★' : ''));
    weaponPicker.value = hero.weapon;
    showWeapon();
    skillList.replaceChildren(...hero.skills.map((skill, index) => {
      const img = new Image(72, 72);
      img.alt = '';
      img.loading = 'lazy';
      img.src = 'guide/spells/' + skill.id + '.webp';
      const button = node('button', img, skillLabel(skill));
      button.type = 'button';
      button.title = skill.name;
      button.setAttribute('aria-label', skillLabel(skill) + ' · ' + skill.name);
      button.addEventListener('click', () => {
        showSkill(index);
        if (location.hash.startsWith('#skill-')) history.replaceState(null, '', '#skill-' + skill.id);
      });
      return button;
    }));
    showSkill(selectedSkill);
    byId('class-link').href = '#class-' + hero.id;
    byId('build-outfit').href = 'book/FIELD_GUIDE.html#' + hero.id + '/Equipment';
    byId('plan-reactions').href = 'book/FIELD_GUIDE.html#' + hero.id + '/Reactions';
    byId('class-notes').href = 'reference/2_0/Classes/' + hero.id + '.html';
  }

  const scenePicker = byId('scene-picker');
  const heroScenes = heroes.map(h => [HERO_FRAME[h.id], h.name.replace(/^The /, ''), '#class-' + h.id])
    .sort((a, b) => a[0] - b[0]);
  const chapters = { heroes: heroScenes, gameplay: GAME_SCENES, spells: SPELL_SCENES };
  const timecode = frame => Math.floor(frame / 1800) + ':' + String(Math.floor(frame / 30) % 60).padStart(2,'0');
  let lastCue = 0;

  function listScenes() {
    const cues = chapters[selected];
    scenePicker.replaceChildren(new Option('Jump to a scene', ''), ...cues.map(([frame,label]) =>
      new Option(timecode(frame) + '   ·   ' + label, frame)));
    scenePicker.parentElement.hidden = !cues.length;
  }
  function seekFilm(id, frame) {
    const address = '#watch-' + id + '-' + frame;
    if (location.hash !== address) {
      if (location.hash.startsWith('#watch-' + id + '-')) history.replaceState(null, '', address);
      else history.pushState(null, '', address);
    }
    showFilm();
    const token = ++lastCue;
    const seek = () => {
      if (selected !== id || lastCue !== token) return;
      player.pause();
      player.removeAttribute('poster');
      player.currentTime = Math.min(frame / 30 + .15, player.duration - .05);
    };
    if (player.readyState >= 1) seek();
    else {
      player.addEventListener('loadedmetadata', seek, { once: true });
      player.preload = 'metadata';
      player.load();
    }
    player.focus({ preventScroll: true });
    byId('films').scrollIntoView({ block: 'start' });
  }
  scenePicker.addEventListener('change', () => {
    if (scenePicker.value !== '') seekFilm(selected, Number(scenePicker.value));
  });
  function addFilmLink(parent, film, hash, title) {
    const shot = chapters[film].find(c => c[2] === hash);
    if (!shot) return;
    const jump = node('a', title);
    jump.className = 'link cue-link';
    jump.href = '#watch-' + film + '-' + shot[0];
    jump.addEventListener('click', event => {
      if (event.ctrlKey || event.altKey || event.metaKey || event.shiftKey || event.button !== 0) return;
      event.preventDefault();
      seekFilm(film, shot[0]);
    });
    parent.append(jump);
  }
  // A paused scene opens its actual field-guide entry, including the selected skill.
  function showPausedScene() {
    const back = byId('film-hero');
    back.hidden = true;
    const frame = Math.floor(player.currentTime * 30 + .002);
    const shot = chapters[selected].reduce((latest,s) => s[0] <= frame ? s : latest, null);
    if (!player.paused) return;
    if (!shot || frame >= 2610) {
      scenePicker.value = '';
      return;
    }
    scenePicker.value = shot[0];
    if (!shot[2]) return;
    let action = 'View in guide';
    let title = shot[1];
    if (selected === 'heroes') {
      const hero = heroes.find(h => shot[2] === '#class-' + h.id);
      const weapon = weapons.find(w => w.id === hero.weapon);
      title = hero.name + '  ·  ' + weapon.name;
      action = 'View profile';
    } else if (selected === 'spells') action = 'See skill paths';
    else if (shot[2].startsWith('#boss-')) action = 'See how to dodge';
    else if (shot[2].startsWith('#region-')) action = 'Open in atlas';
    back.href = shot[2];
    back.textContent = title + '  ·  ' + action + ' ↓';
    back.hidden = false;
  }
  for (const event of ['pause', 'seeked', 'play', 'ended']) {
    player.addEventListener(event, showPausedScene);
  }
  byId('class-film').addEventListener('click', event => {
    if (event.ctrlKey || event.altKey || event.metaKey || event.shiftKey || event.button !== 0) return;
    const frame = HERO_FRAME[activeClass().id];
    if (!Number.isFinite(frame)) return;
    event.preventDefault();
    seekFilm('heroes', frame);
  });
  listScenes();
  showFilm();

  function loadClassLink() {
    if (!location.hash.startsWith('#class-')) return;
    const target = location.hash.slice(7);
    if (!heroes.some(hero => hero.id === target)) return;
    if (classPicker.value !== target) {
      classPicker.value = target;
      showHero();
    }
    byId('classes').scrollIntoView();
  }

  fill(classPicker, heroes, (hero, i) => String(i + 1).padStart(2, '0') + '  ·  ' + hero.name.replace(/^The /, ''));
  classPicker.addEventListener('change', () => {
    showHero();
    if (location.hash.startsWith('#class-') || location.hash.startsWith('#skill-')) {
      history.replaceState(null, '', '#class-' + activeClass().id);
    }
  });
  weaponPicker.addEventListener('change', showWeapon);
  byId('roll').addEventListener('click', () => {
    const jump = 1 + Math.floor(Math.random() * (heroes.length - 1));
    classPicker.selectedIndex = (classPicker.selectedIndex + jump) % heroes.length;
    classPicker.dispatchEvent(new Event('change'));
  });
  showHero();
  loadClassLink();
  window.addEventListener('hashchange', loadClassLink);

  // Choosing the opposite element swaps the two instead of leaving an invalid pair.
  const first = byId('first');
  const second = byId('second');
  const elements = [...new Set(reactions.flatMap(r => [r.first, r.second]))].sort();
  let a = 'Ember', b = 'Force';
  function showReaction(changed) {
    if (first.value === second.value) {
      if (changed === first) second.value = a;
      else first.value = b;
    }
    a = first.value;
    b = second.value;
    const result = reactions.find(r => (r.first === a && r.second === b) || (r.first === b && r.second === a));
    byId('first-art').src = 'guide/lenses/' + a + '.webp';
    byId('second-art').src = 'guide/lenses/' + b + '.webp';
    byId('outcome').replaceChildren(
      node('h4', result.name, node('small', result.hint.slice(result.name.length).trim())),
      node('p', result.effect)
    );
  }
  for (const control of [first, second]) {
    control.replaceChildren(...elements.map(name => new Option(name, name)));
    control.addEventListener('change', () => showReaction(control));
  }
  first.value = a;
  second.value = b;
  showReaction();

  const regionPicker = byId('region-picker');
  const foePicker = byId('foe-picker');
  const bossTab = byId('boss-tab');
  const monsterTab = byId('monster-tab');
  let showingBosses = true;
  let bossIndex = 0;
  let monsterIndex = 0;

  function showRegion() {
    const i = regionPicker.selectedIndex;
    const region = regions[i];
    byId('region-guide').href = 'book/ATLAS.html#' + region.id;
    byId('region-count').textContent = count(i, regions.length);
    byId('region-art').src = 'guide/regions/' + region.id + '.webp';
    byId('region-art').alt = region.name + ' on floor ' + region.floor;
    const weather = [region.style, region.state, region.event].filter(Boolean);
    const features = ['room', 'chest', 'trap', 'secret'].map(type => {
      const number = region[type + 's'];
      return number + ' ' + type + (number === '1' ? '' : 's');
    });
    byId('region-info').replaceChildren(
      label('Floor ' + region.floor + '  ·', weather.join('  ·  ')),
      node('p', features.join('  ·  ')),
      node('p', 'Look for the bell on the fifth floor of a stretch. Win the fight to earn the region’s seal.')
    );
    addFilmLink(byId('region-info'), 'gameplay', '#region-' + region.id, 'Watch this region in the film');
  }

  function compareWeapon() {
    // The catalog's strong/weak columns describe the attack against this hide.
    const foe = (showingBosses ? bosses : monsters)[foePicker.selectedIndex];
    const weapon = weapons.find(w => w.id === weaponPicker.value);
    const plus = weapon.attack === foe.strong;
    const minus = weapon.attack === foe.weak;
    const effect = plus ? '+15% damage' : minus ? '−10% damage' : 'normal damage';
    const here = byId('foe-comparison');
    const link = node('a', weapon.name);
    link.href = '#classes';
    const result = node('span', effect);
    result.className = plus ? 'advantage' : minus ? 'disadvantage' : '';
    here.replaceChildren(link, ' (' + weapon.attack + ') deals ', result, ' on basic attacks against ' + foe.name + '.');
  }

  function showEnemy() {
    const i = foePicker.selectedIndex;
    if (showingBosses) bossIndex = i;
    else monsterIndex = i;
    const list = showingBosses ? bosses : monsters;
    const foe = list[i];
    byId('enemy-guide').href = 'book/BESTIARY.html#' + foe.id;
    const group = showingBosses ? 'bosses' : 'monsters';
    byId('foe-count').textContent = count(i, list.length);
    byId('foe-art').src = 'guide/' + group + '/' + foe.id + '.webp';
    byId('foe-art').alt = showingBosses ? foe.name + ' in a practice fight' : foe.name;
    const match = [foe.strong + ' +15%', foe.weak + ' −10%'];
    const comparison = node('p');
    comparison.id = 'foe-comparison';
    byId('foe-info').replaceChildren(
      label(foe.hide + ' armor  ·', match.join('  ·  ')),
      node('p', foe.tell || foe.counter),
      comparison,
      node('details', node('summary', 'Field notes'), node('p', foe.observation), label('Material', foe.part))
    );
    compareWeapon();
    if (showingBosses) addFilmLink(byId('foe-info'), 'gameplay', '#boss-' + foe.id, 'See this fight in the film');
    const more = byId('foe-info').querySelector('details');
    if (foe.tell) more.append(node('p', foe.counter));
    const homes = regions.filter(r => foe.regions.includes(r.id)).map(r => r.name);
    if (homes.length) more.append(label('Found in', homes.join(', ')));
  }

  function changeList(isBoss) {
    showingBosses = isBoss;
    bossTab.setAttribute('aria-pressed', String(showingBosses));
    monsterTab.setAttribute('aria-pressed', String(!showingBosses));
    fill(foePicker, showingBosses ? bosses : monsters);
    foePicker.selectedIndex = showingBosses ? bossIndex : monsterIndex;
    showEnemy();
  }
  fill(regionPicker, regions);
  regionPicker.addEventListener('change', showRegion);
  foePicker.addEventListener('change', showEnemy);
  bossTab.addEventListener('click', () => changeList(true));
  monsterTab.addEventListener('click', () => changeList(false));
  showRegion();
  changeList(true);
  function openEntry() {
    const hash = location.hash;
    const timed = sceneFromHash();
    if (timed) {
      seekFilm(timed[1], Number(timed[2]));
      return;
    }
    const target = hash.slice(hash.indexOf('-') + 1);
    const focus = id => byId(id).scrollIntoView({block:'start'});
    if (hash.startsWith('#skill-')) {
      const hero = heroes.find(h => h.skills.some(s => s.id === target));
      if (!hero) return;
      classPicker.value = hero.id;
      selectedSkill = hero.skills.findIndex(s => s.id === target);
      showHero();
      byId('paths').open = true;
      focus('skill-list');
    } else if (hash.startsWith('#region-') && regions.some(r => r.id === target)) {
      regionPicker.value = target;
      showRegion();
      focus('region-picker');
    } else if (hash.startsWith('#boss-') && bosses.some(f => f.id === target)) {
      changeList(true);
      foePicker.value = target;
      showEnemy();
      focus('bosses');
    }
  }
  openEntry();
  window.addEventListener('hashchange', openEntry);
})();
