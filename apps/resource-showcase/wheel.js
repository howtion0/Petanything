export function actionWheel(resource, onChange) {
  const actions = resource.actions;
  let index = Math.max(0, actions.findIndex(a => a.id === resource.defaultAction));
  const root = document.createElement('div'); root.className = 'action-wheel';
  const drum = document.createElement('div'); drum.className = 'wheel-drum'; drum.tabIndex = 0;
  drum.setAttribute('role','spinbutton'); drum.setAttribute('aria-label',resource.name+'预览动作');
  drum.setAttribute('aria-valuemin','1'); drum.setAttribute('aria-valuemax',String(actions.length));
  const rows = [-1,0,1].map(offset => {
    const row = document.createElement('span'); row.className = offset ? 'wheel-neighbor' : 'wheel-current';
    row.addEventListener('click', () => step(offset || 1)); drum.append(row); return row;
  });
  const controls = document.createElement('div'); controls.className = 'wheel-arrows';
  for (const [label,delta,text] of [['上一个动作',-1,'⌃'],['下一个动作',1,'⌄']]) {
    const button = document.createElement('button'); button.type='button'; button.textContent=text;
    button.setAttribute('aria-label',resource.name+label); button.disabled=actions.length<2;
    button.addEventListener('click',()=>step(delta)); controls.append(button);
  }
  const count = document.createElement('small'); count.className='wheel-count';
  root.append(drum,controls,count);
  function render() {
    rows.forEach((row,i)=>{row.textContent=actions.length<2 && i!==1 ? '' : actions[(index+i-1+actions.length)%actions.length].label;});
    drum.setAttribute('aria-valuenow',String(index+1)); drum.setAttribute('aria-valuetext',actions[index].label);
    count.textContent=actions.length>1 ? `${index+1} / ${actions.length}` : '无独立动作文件';
  }
  function step(delta) {index=(index+delta+actions.length)%actions.length; render(); onChange(actions[index].id);}
  let wheelTime=0,touchY=0;
  drum.addEventListener('wheel',e=>{e.preventDefault(); if(Math.abs(e.deltaY)>2 && performance.now()-wheelTime>180){wheelTime=performance.now();step(Math.sign(e.deltaY));}},{passive:false});
  drum.addEventListener('keydown',e=>{if(['ArrowUp','ArrowDown','Home','End'].includes(e.key)){e.preventDefault();step(e.key==='Home' ? -index : e.key==='End' ? actions.length-1-index : e.key==='ArrowDown'?1:-1);}});
  drum.addEventListener('touchstart',e=>{touchY=e.touches[0].clientY;},{passive:true});
  drum.addEventListener('touchend',e=>{const d=touchY-e.changedTouches[0].clientY;if(Math.abs(d)>15)step(Math.sign(d));});
  render(); return {element:root,next:()=>step(1)};
}
