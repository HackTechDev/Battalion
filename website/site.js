// La liste des monstres : un seul à la fois, à la souris ou avec les flèches.
// Sans JavaScript, tous sont affichés les uns sous les autres.
{
    const tabs = [...document.querySelectorAll('.list a')];
    const show = (tab, focus) => {
        for (const t of tabs) {
            const on = t === tab;
            t.setAttribute('aria-selected', on);
            t.tabIndex = on ? 0 : -1;
            document.getElementById(t.hash.slice(1)).classList.toggle('on', on);
        }
        if (focus)
            tab.focus();
    };

    document.documentElement.classList.add('js');
    show(tabs.find(t => t.hash === location.hash) || tabs[1]);
    tabs.forEach((tab, i) => {
        tab.addEventListener('click', e => { e.preventDefault(); show(tab); });
        tab.addEventListener('keydown', e => {
            const step = { ArrowDown: 1, ArrowRight: 1, ArrowUp: -1, ArrowLeft: -1 }[e.key];
            if (step) {
                e.preventDefault();
                show(tabs[(i + step + tabs.length) % tabs.length], true);
            }
        });
    });
}

// Le jeu est dans jeu/, fabriqué par « make site ». S'il n'y est pas, ou si la page
// est ouverte sans serveur, ses liens mènent à l'explication.
{
    const missing = () => {
        for (const link of document.querySelectorAll('a.webgame'))
            link.href = '#jouer';
        document.querySelector('.absent').hidden = false;
    };
    if (location.protocol === 'file:')
        missing();
    else
        fetch('jeu/index.html', { method: 'HEAD' }).then(answer => { if (!answer.ok) missing(); }, missing);
}
