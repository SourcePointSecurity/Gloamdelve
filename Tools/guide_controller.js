// Browser input shared by the offline field guide and atlas. Enable only on
// explicit request and while the page is in focus. No device IDs are kept.
// Pass vertical:true for a grid. Otherwise D-pad up/down scrolls the page.
window.GloamGamepad=function({button,panel,status,action,vertical=false,stop=()=>{}}){
  const names=["A","B","X","Y","LB","RB","LT","RT","View","Menu","LS","RS"];
  let enabled=false, frame=0, armed=false, previous=[], moving=0, repeat=0, last=0;
  function controls(active){
    if(frame) cancelAnimationFrame(frame);
    enabled=active;
    button.setAttribute("aria-pressed",String(active));
    button.textContent=active?"Xbox on":"Xbox controls";
    panel.hidden=!active;
    if(!active) stop();
    armed=false;
    frame=active?requestAnimationFrame(tick):0;
  }
  function notice(text){
    if(status.textContent!==text) status.textContent=text;
  }
  function unsupported(){
    controls(false);
    button.textContent="Xbox unavailable";
    button.disabled=true;
    button.title="Your browser cannot read gamepads here. Use the on-screen buttons or arrow keys.";
  }
  button.onclick=()=>controls(!enabled);
  function tick(now){
    if(!enabled) return;
    frame=requestAnimationFrame(tick);
    if(document.hidden||!document.hasFocus()){
      armed=false;
      return;
    }
    let gamepad;
    try{
      gamepad=Array.from(navigator.getGamepads()).find(p=>p&&p.connected&&p.mapping==="standard");
    }catch{
      unsupported();
      return;
    }
    if(!gamepad){
      armed=false;
      notice("Connect an Xbox controller and press a button.");
      return;
    }
    const held=gamepad.buttons.map(b=>b.pressed);
    const axis=i=>gamepad.axes[i]||0;
    const left=axis(0), down=vertical?axis(1):0;
    const dpad=held[14]?-1:held[15]?1:!vertical?0:held[12]?-2:held[13]?2:0;
    const stick=Math.max(Math.abs(left),Math.abs(down))<.55?0:
      Math.abs(down)>Math.abs(left)?2*Math.sign(down):Math.sign(left);
    const step=dpad||stick;
    const scroll=!vertical&&held[12]?-1:!vertical&&held[13]?1:Math.abs(axis(3))>.25?axis(3):0;
    if(!armed){
      // Ignore the initial wake-up press and any held input on focus regain.
      armed=!held.some(Boolean)&&!step&&!scroll;
      previous=held;
      moving=0;
      last=now;
      notice(armed?"Xbox connected":"Release the controls to browse.");
      return;
    }
    const press=i=>held[i]&&!previous[i];
    const elapsed=Math.min(now-last,80);
    last=now;
    const key=names.findIndex((name,i)=>press(i));
    if(key>=0) action(names[key],1);
    else if(step&&(moving!==step||now>=repeat)){
      action(Math.abs(step)===2?"vertical":"move",Math.sign(step));
      repeat=now+(moving===step?160:430);
    }else if(scroll) action("scroll",scroll*elapsed*.72);
    previous=held;
    moving=step;
  }
  if(typeof navigator.getGamepads!=="function") unsupported();
  window.addEventListener("blur",()=>{armed=false;});
  window.addEventListener("pagehide",()=>controls(false));
  return ()=>controls(false);
};
