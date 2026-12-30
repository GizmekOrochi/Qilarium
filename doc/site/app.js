/* Offline navigation, search and interactive reference tools. No server required. */
'use strict';
const $ = (s, root=document) => root.querySelector(s);
const $$ = (s, root=document) => Array.from(root.querySelectorAll(s));
const el = (tag, text, cls) => {const e=document.createElement(tag); if (text!==undefined) e.textContent=text; if(cls)e.className=cls; return e};
const byId = id => document.getElementById(id);
const icon = kind => $('.i-'+kind, $('#icons').content).cloneNode(true);
const anchor = (target, title) => {const a=el('a',title);a.href='#'+target;return a};
const pages = $$('article[data-label]');
const snippets = $$('.example');
const headers = Object.entries(HEADERS).map(([path,src])=>{
    const file=path.split('/').pop();
    const id='api-'+file.slice(0,-4);
    return {path,src,id,file,area:path.split('/').length>2?path.split('/')[1]:'root',summary:(src.match(/@brief\s+([^\n]+)/)||[])[1]||file};
});
// Read annotated declarations directly from the same headers as the source view.
// Keep the full source alongside this quick lookup, including inline definitions.
function declarations(h){
    const members=[], scopes=[];
    // Track the enclosing class so a free function and a member with the same
    // spelling keep their identities, even in a header defining several types.
    let cursor=0;
    function enterScope(offset){
        const code=h.src.slice(cursor,offset);
        cursor=offset;
        const tokens=/\/\*[\s\S]*?\*\/|\/\/[^\n]*|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|^\s*(class|struct)\s+(\w+)(?:\s+final)?\s*(?::[^{;]*)?\{|^\s*(public|protected|private)\s*:|[{}]/gm;
        for(const t of code.matchAll(tokens)){
            if(t[1])scopes.push({name:t[2],visible:t[1]==='struct'});
            else if(t[3]&&scopes.length)scopes.at(-1).visible=t[3]==='public';
            else if(t[0]==='{')scopes.push({visible:true});
            else if(t[0]==='}')scopes.pop();
        }
        return scopes.at(-1);
    }
    for(const match of h.src.matchAll(/\/\*\*(?!<)([\s\S]*?)\*\//g)){
        const comment=match[1].replace(/^\s*\* ?/gm,'').trim();
        if(comment.includes('@file')||!/@(brief|return|param|retval)\b/.test(comment))continue;
        const scope=enterScope(match.index);
        if(scope&&!scope.visible)continue;
        const after=h.src.slice(match.index+match[0].length).trimStart();
        if(!after || /^(?:#|\/|friend\s|using\s|typedef\s)/.test(after))continue;
        const template=after.match(/^template\s*<[^\n]+>\s*/)?.[0]||'';
        const start=after.slice(template.length);
        const fn=start.match(/^([\w:\s*&~<>,]+?)\s*\(/);
        if(!fn||fn[1].includes('\n\n')||fn[1].length>190)continue;
        let depth=1,i=fn[0].length;
        for(;depth&&i<start.length&&i<1250;i++){
            if(start[i]==='(')depth++;
            if(start[i]===')')depth--;
        }
        if(depth)continue;
        const qualifier=start.slice(i).match(/^\s*((?:(?:const|noexcept|override|final|&|\s|=\s*0)\b\s*)*)/);
        const signature=(template+start.slice(0,i)+(qualifier?.[1]?' '+qualifier[1]:'')).replace(/\s+/g,' ').replace(/\( /g,'(').trim();
        const name=fn[1].trim().match(/~?[\w]+$/)?.[0];
        if(!name||name==='operator'||name==='static_assert')continue;
        const tags=comment.split(/\n(?=@\w+)/).map(s=>s.trim());
        const brief=(tags.find(s=>s.startsWith('@brief'))||'').replace(/^@brief\s*/,'').replace(/\s+/g,' ');
        const rows=[];
        for(const v of tags){
            const entry=v.match(/^@(param|tparam|throws|throw|retval|return|warning|note|pre|post|see|details)(\[[^\]]+\])?\s+([\s\S]*)/);
            if(!entry)continue;
            const key=entry[1], rest=entry[3].trim().replace(/\s+/g,' ');
            const tag={return:'Returns',pre:'Requires',post:'Afterwards',note:'Note',see:'See also',warning:'Warning',details:'Details'}[key];
            if(tag)rows.push([tag,rest]);
            else {
                const [id,...words]=rest.split(' ');
                const prefix=key.startsWith('throw')?'Throws ':key==='retval'?'Returns ':'';
                rows.push([prefix+id+(entry[2]?' '+entry[2]:''),words.join(' ')]);
            }
        }
        const n=members.filter(e=>e.name===name).length;
        const anchorId=h.id+'--'+name+(n?'-'+(n+1):'');
        const qualified=scope?.name?scope.name+'::'+name:name;
        members.push({name,qualified,signature,brief,rows,anchorId});
    }
    return members;
}
const annotations=new Map(headers.map(h=>[h.id,declarations(h)]));
function human(s){return s.replace(/@c\s+|@p\s+|@ref\s+|`/g,'')}
function signatureList(h,reader){
    const members=annotations.get(h.id);
    if(!members.length)return;
    const title=el('h3','Annotated declarations');
    const div=el('section',undefined,'members');
    const bar=el('div',undefined,'members-head');
    const srcButton=el('button','View source ↓');
    srcButton.onclick=()=>$('.snippet',reader).scrollIntoView();
    bar.append(title,srcButton);reader.append(bar,div);
    for(const m of members){
        const d=el('details');d.id=m.anchorId;
        const summary=el('summary');summary.append(el('code',m.signature));
        const body=el('div');
        if(m.brief)body.append(el('p',human(m.brief)));
        const dl=el('dl');
        for(const [k,v] of m.rows)dl.append(el('dt',k),el('dd',human(v)));
        if(m.rows.length)body.append(dl);
        body.append(anchor(m.anchorId,'Link to declaration'));
        d.append(summary,body);div.append(d);
    }
    reader.append(el('h3','Header source'));
}


const references=new Map(headers.map(h=>[h.id,h]));
const grouped = p => p.dataset.group+' / '+p.dataset.label;
const textOf = node=>node.textContent.replace(/\s+/g,' ').trim();
const chapterIndex=pages.map(p=>({id:p.id,title:p.dataset.label,section:p.dataset.group,body:textOf(p),heading:textOf($('h1',p))}));
let current, toast, selected=0, focusResult=null;
const keys=$('#query'), finder=$('#finder');
function msg(t) {$('#notice').textContent=t;clearTimeout(toast);toast=setTimeout(()=>$('#notice').textContent='',1900)}
function toggleRail(show) {
    document.body.classList.toggle('showmenu',show);
    $('.menu').setAttribute('aria-expanded',String(show));
    $('.menu').setAttribute('aria-label',show?'Close navigation':'Open navigation');
}
$('.menu').addEventListener('click',()=>toggleRail(!document.body.classList.contains('showmenu')));
$('#shade').onclick=()=>toggleRail(false);
$('#top').onclick=()=>window.scrollTo(0,0);
$('#theme').onclick=()=>{
    const root=document.documentElement;
    root.dataset.theme=root.dataset.theme==='light'?'dark':'light';
    try{localStorage.setItem('q.theme',root.dataset.theme)}catch{}
};
function highlight(pre,mode){
    if(pre.dataset.done)return;
    const c=$('code',pre);
    if(!c)return;
    pre.dataset.done='1';
    const raw=c.textContent;
    const words=new Set('enum typedef struct const auto void char int bool float double string function for while if else do break continue return switch case default true false null nullptr repeat times unless import export namespace using class public private static constexpr explicit inline template typename consteval throw try catch include define endif ifndef unsigned long noexcept virtual operator new delete override final'.split(' '));
    const special=new Set('language lang reflect Language Feature Handle std qilarium'.split(' '));
    const parts=/(\/\/[^\n]*|\/\*[\s\S]*?\*\/|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|[a-zA-Z_]\w*|\b\d+(?:\.\d+)?\b)/g;
    const frag=document.createDocumentFragment();
    const lines=raw.split('\n').length;
    let n=1;
    const line=()=>{if(lines>1){let l=el('span','','line');l.dataset.n=n++;l.setAttribute('aria-hidden','true');frag.append(l)}};
    function push(s,cls){
        s.split('\n').forEach((v,i)=>{if(i){frag.append('\n');line()} if(v)frag.append(cls?el('span',v,cls):v)});
    }
    let off=0; line();
    for(const m of raw.matchAll(parts)){
        if(m.index>off)push(raw.slice(off,m.index));
        const v=m[0];off=m.index+v.length;
        const style=v[0]==='/'?'com':/^['"]/.test(v)?'str':/^\d/.test(v)?'num':words.has(v)?'kw':special.has(v)||/^V\d+$/.test(v)?'spec':/^\s*\(/.test(raw.slice(off,off+5))|| (mode==='sh'&&/^(make|qilarium|cmake|ctest)$/.test(v))?'fun':'';
        push(v,style);
    }
    push(raw.slice(off));c.replaceChildren(frag);
}
function displayHeader(h){
    const reader=$('#header-file');
    reader.replaceChildren();
    reader.hidden=false;
    const crumb=el('div',undefined,'crumb');
    crumb.append(anchor('api','C++ reference'),el('span','/'),el('span',h.area==='root'?'Root headers':h.area));
    reader.append(crumb,el('h1',h.file),el('p',h.summary,'lead'));
    const path=el('p');path.append(el('code','#include <'+h.path+'>'));reader.append(path);
    const includes=el('div',undefined,'includes');
    for(const [,name] of h.src.matchAll(/^#include\s+["<]([^>"]+)\.hpp[>"]/gm)){
        const id='api-'+name.split('/').pop();
        if(references.has(id))includes.append(anchor(id,references.get(id).file));
    }
    if(includes.childElementCount)reader.append(el('h3','Project dependencies'),includes);
    signatureList(h,reader);
    const bar=el('div',undefined,'codebar'), block=el('div',undefined,'snippet'),pre=el('pre'), actions=el('div');
    bar.append(el('span',h.file),actions);
    for(const [name,label] of [['save','Download header'],['copy','Copy code']]){
        const b=el('button',undefined,name);b.append(icon(name));b.title=label;b.setAttribute('aria-label',label);actions.append(b);
    }
    pre.tabIndex=0;
    pre.append(el('code',h.src));block.dataset.mode='cpp';block.append(bar,pre);reader.append(block);
    reader.append(anchor('api','← Back to all headers'));
}
function populateToc(page){
    const toc=$('#toc');toc.replaceChildren();
    const headings=$$('h2',page);
    if(!headings.length)return;
    toc.append(el('strong','On this page'));
    for(const h of headings)toc.append(anchor(h.id,textOf(h)));
}
function position(){
    const links=$$('#toc a');
    if(!links.length)return;
    let active=links[0];
    for(const a of links)if(byId(a.hash.slice(1)).getBoundingClientRect().top<=112)active=a;
    for(const a of links)a.classList.toggle('here',a===active);
}
let tick=false;
window.addEventListener('scroll',()=>{if(!tick){tick=true;requestAnimationFrame(()=>{position();tick=false})}},{passive:true});
const blank=()=>el('p','No matches. Try a shorter word.');
function displayCatalog(kind){
    const list=byId(kind+'list'), filter=byId(kind+'filter'), sel=byId(kind+'select');
    const api=kind==='api';
    if(!sel.options.length){
        for(const [key,val] of api?[['','All headers'],['language','Language'],['assets','Assets'],['engine','Engine'],['root','Root headers']]:[['','All examples'],['qlm','Qilarium'],['cpp','C++20'],['error','Diagnostics'],['inspect','Inspection & trace'],['repl','REPL']]){
            sel.append(new Option(val,key));
        }
        filter.oninput=sel.onchange=()=>displayCatalog(kind);
    }
    const query=filter.value.toLowerCase().trim(), area=sel.value;
    list.replaceChildren();
    const result=(id,title,sub)=>{
        const a=anchor(id);a.append(icon('arrow'),el('b',title),el('small',sub));list.append(a);
    };
    if(api){
        for(const h of headers){
            if(area&&h.area!==area)continue;
            if(query&&!(h.path+'\n'+h.src).toLowerCase().includes(query)&&!annotations.get(h.id).some(m=>(m.qualified+'()').toLowerCase().includes(query)))continue;
            result(h.id,h.file,h.path+'  ·  '+h.summary);
        }
    }else{
        for(const ex of snippets){
            const mode=ex.dataset.command, file=ex.dataset.file, page=ex.closest('article');
            if(area==='qlm'&&(mode==='cpp'||mode==='repl')||area==='cpp'&&mode!=='cpp'||area==='repl'&&mode!=='repl'||area==='error'&&!$('.err',ex)||area==='inspect'&&!['ast','tokens','check','trace'].includes(mode))continue;
            if(query&&!(file+' '+grouped(page)+' '+textOf(ex)).toLowerCase().includes(query))continue;
            result(ex.id,file,grouped(page)+'  ·  '+(mode==='cpp'?'C++20':mode));
        }
    }
    const count=list.childElementCount;
    byId(kind+'count').textContent=count+' '+(api?'header':'example')+(count===1?'':'s');
    if(!count)list.append(blank());
}
if(window.DOC_API){
    const a=el('a','Open the Doxygen class and member index ↗');a.href=window.DOC_API;$('#doxygen').append(a);
}
const requirements = new Map($$('#features-table tbody tr').map(row=>[$('button',row).textContent,$$('td:nth-child(2) button',row).map(b=>b.textContent)]));
function dependency(id){
    const view=$('#dependency');view.replaceChildren(el('h3',id));
    const group=(title,ids)=>{
        const line=el('div');line.append(el('strong',title+'  '));
        for(const item of ids)line.append(el('button',item,'feat'));
        if(!ids.length)line.append(' None');
        view.append(line);
    };
    group('Requires',requirements.get(id));
    group('Required by',[...requirements].filter(([,deps])=>deps.includes(id)).map(([k])=>k));
}
dependency('arithmetic');
$('#findFeature').oninput=e=>{
    const term=e.target.value.toLowerCase().trim();
    for (const tr of $$('#features-table tbody tr'))tr.hidden=!$('button',tr).textContent.toLowerCase().includes(term);
};
function show(){
    const id=location.hash.slice(1)||'home';
    const header=references.get(id.split('--')[0]);
    const dest=byId(id);
    const p=header?$('#header-file'):dest?.closest('article[data-label]')||$('#home');
    const sid=header?'api':p.id;
    toggleRail(false);
    if(header)displayHeader(header);
    if(current!==p||header){
        current?.classList.remove('visible');
        current=p;p.classList.add('visible');
        document.body.classList.toggle('wide',['home','api','examples'].includes(sid));
        if(p.id==='api')displayCatalog('api');
        if(p.id==='examples')displayCatalog('library');
        for(const block of $$('.snippet',p))highlight($('pre',block),block.dataset.mode);
        const active=$('.rail a[aria-current]');active?.removeAttribute('aria-current');
        const target=$('.rail a[href="#'+sid+'"]');
        if(target){
            target.closest('details').open=true;target.setAttribute('aria-current','page');
            const b=target.getBoundingClientRect(),rail=$('.rail');
            if(b.bottom>innerHeight-30||b.top<90)rail.scrollTop+=b.top-innerHeight*.37;
        }
        const category=byId(sid).dataset.group;
        const index=['Language','Control & functions','Reflection & versions'].includes(category)?1:['Engine','Assets'].includes(category)?2:category==='C++ integration'?3:0;
        $$('.primarylinks a').forEach((a,i)=>a.classList.toggle('active',i===index));
        populateToc(p);
        document.title=(header?header.file:p.id==='home'?'Documentation':textOf($('h1',p)))+' · Qilarium';
    }
    if(dest&&dest!==p&&p.contains(dest)) dest.scrollIntoView({block:'start'});
    else window.scrollTo(0,0);
    if(header){
        const needle=focusResult||$('#apifilter').value.trim();
        const pre=$('pre',p);
        const key=needle?.toLowerCase().replace(/\(\)$/,'');
        const hit=key&&annotations.get(header.id).find(m=>[m.name,m.qualified].some(x=>x.toLowerCase()===key));
        const selectedMember=$$('.members details',p).find(d=>d.id===id)||byId(hit?.anchorId);
        if(selectedMember){selectedMember.open=true;selectedMember.scrollIntoView()}
        else if(needle){
            const idx=header.src.toLowerCase().indexOf(needle.toLowerCase());
            if(idx>=0)pre.scrollTop=(header.src.slice(0,idx).split('\n').length-3)*parseFloat(getComputedStyle(pre).lineHeight);
        }
    }
    focusResult=null;position();
}
if('scrollRestoration'in history)history.scrollRestoration='manual';
window.addEventListener('hashchange',show);
function selectHit(idx,move=true){
    const hits=$$('#hits a');
    selected=Math.min(Math.max(0,idx),hits.length-1);
    hits.forEach((a,i)=>a.setAttribute('aria-selected',String(i===selected)));
    if(move&&hits[selected])hits[selected].scrollIntoView({block:'nearest'});
}
function search(){
    const q=keys.value.trim().toLowerCase(), tokens=q.split(/\s+/);
    const matches=[];
    const submit=(id,title,sub,body='',bonus=0)=>{
        const l=title.toLowerCase(),t=(title+' '+sub).toLowerCase(),b=body.toLowerCase();
        if(!tokens.every(x=>t.includes(x)||b.includes(x)))return;
        const score=(l===q?180:l.startsWith(q)?100:l.includes(q)?75:t.includes(q)?52:b.includes(q)?20:0)+bonus;
        matches.push({id,title,sub,score});
    };
    if(!q){
        for(const id of ['quick','precedence','grammar','history','embedding','examples','api'])submit(id,byId(id).dataset.label,byId(id).dataset.group);
    }else{
        for(const item of chapterIndex)submit(item.id,item.title,item.section+'  ·  '+item.heading,item.body,18);
        for(const h of headers){
            submit(h.id,h.file,'C++  ·  '+h.path,h.src);
            if(q.length<2)continue;
            for(const m of annotations.get(h.id)){
                const key=m.qualified;
                if(!key.toLowerCase().includes(q.replace(/\(\)$/,'')))continue;
                submit(m.anchorId,key+'()','Declaration  ·  '+h.file+'  ·  '+m.signature,'',m.name.toLowerCase()===q?115:5);
            }
        }
        for(const ex of snippets)submit(ex.id,ex.dataset.file,'Example  ·  '+grouped(ex.closest('article')),textOf(ex),6);
        for(const h of $$('article[data-label] h2'))submit(h.id,textOf(h),grouped(h.closest('article')),'',10);
        matches.sort((a,b)=>b.score-a.score);
    }
    const results=$('#hits');results.replaceChildren();results.scrollTop=0;
    results.append(el('div',!q?'Jump to':matches.length?matches.length+' matches':'No matches. Try a symbol, filename or shorter phrase.','hint'));
    for(const m of matches.slice(0,60)){
        const a=anchor(m.id,m.title);a.append(el('small',m.sub));results.append(a);
    }
    selectHit(0,false);
}
function openSearch(){
    if(finder.open)return;
    toggleRail(false);keys.value='';search();finder.showModal();keys.focus();
}
$('#search').onclick=openSearch;$('#exit').onclick=()=>finder.close();
finder.addEventListener('click',e=>{if(e.target===finder){const r=finder.getBoundingClientRect();if(e.clientY<r.top||e.clientY>r.bottom||e.clientX<r.left||e.clientX>r.right)finder.close()}});
keys.oninput=search;
keys.onkeydown=e=>{
    if(e.key==='ArrowDown'||e.key==='ArrowUp'){e.preventDefault();selectHit(selected+(e.key==='ArrowDown'?1:-1))}
    if(e.key==='Enter'){e.preventDefault();$$('#hits a')[selected]?.click()}
};
document.addEventListener('keydown',e=>{
    if(e.key==='Escape'){toggleRail(false);if(finder.open){e.preventDefault();finder.close()}}
    if((e.key==='/'&&!e.ctrlKey&&!e.metaKey&&!e.altKey&&!/INPUT|TEXTAREA|SELECT/.test(e.target.tagName)) || (e.key.toLowerCase()==='k'&&(e.ctrlKey||e.metaKey))){
        e.preventDefault();openSearch();
    }
});
async function copyText(s){
    try{await navigator.clipboard.writeText(s);return true}catch{
        const t=el('textarea');t.value=s;t.style.position='fixed';t.style.opacity='0';document.body.append(t);t.select();
        try{return document.execCommand('copy')}finally{t.remove()}
    }
}
document.addEventListener('click',async e=>{
    const a=e.target.closest('a');
    if(a?.getAttribute('href')?.startsWith('#')){
        if(a.closest('#hits')){focusResult=keys.value.trim();finder.close()}
        if(a.hash==='#main'){e.preventDefault();$('#main').focus();return}
        toggleRail(false);
        if(location.hash===a.hash){e.preventDefault();show()}
    }
    const b=e.target.closest('button');
    if(!b)return;
    if(b.dataset.tab){
        for(const btn of $$('[data-tab]'))btn.setAttribute('aria-pressed',String(btn===b));
        for(const d of $$('[data-panel]'))d.hidden=d.dataset.panel!==b.dataset.tab;
    }
    if(b.matches('.feat')){dependency(b.textContent);$('#dependency').scrollIntoView({block:'nearest'})}
    const block=b.closest('.snippet');
    if(!block)return;
    const src=$('pre code',block).textContent;
    if(b.matches('.copy')){
        const ok=await copyText(src);
        msg(ok?'Copied to clipboard':'Select the code and copy it manually');
        if(ok){b.replaceChildren(icon('check'));setTimeout(()=>b.replaceChildren(icon('copy')),1400)}
    }
    if(b.matches('.save')){
        const a=el('a');a.download=textOf($('.codebar span',block));
        a.href=URL.createObjectURL(new Blob([src.endsWith('\n')?src:src+'\n'],{type:'text/plain;charset=utf-8'}));
        a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1500);
    }
});
show();

