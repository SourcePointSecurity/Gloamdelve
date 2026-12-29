// Local atlas bindings. The poller also serves FIELD_GUIDE.html.
(()=>{
  const dialog=$("enlarged");
  function hidePhoto(){
    if(dialog.open) dialog.close();
  }
  $("dismiss").onclick=hidePhoto;
  function action(name,value){
    const soundtrack=!$("soundtrack").hidden;
    if(name==="View"){
      hidePhoto();
      scorePanel(!soundtrack);
    }else if(name==="Menu"&&soundtrack&&!dialog.open){
      const player=$("player");
      if(player.paused) player.play().catch(()=>$("track").textContent="Use the play button in your browser.");
      else player.pause();
    }else if((name==="LS"||name==="RS")&&soundtrack&&!dialog.open){
      const current=$("chapters").selectedIndex;
      markScore((current+(name==="LS"?-1:1)+chapters.length)%chapters.length,true);
      window.scrollTo(0,0);
    }else if(name==="B"){
      if(dialog.open) hidePhoto();
      else if(soundtrack) scorePanel(false);
      else{
        $("search").value="";
        $("group").value="all";
        filter();
        window.scrollTo(0,0);
      }
    }else if(name==="A"&&visible.length){
      if(dialog.open) hidePhoto();
      else preview(-1);
    }else if(name==="LT"||name==="RT"){
      turnItem(name==="RT"?1:-1);
    }else if(name==="Y"){
      hidePhoto();
      const select=$("group");
      select.selectedIndex=(select.selectedIndex+1)%select.options.length;
      filter();
      window.scrollTo(0,0);
    }else if(name==="X"&&visible.length){
      hidePhoto();
      const notes=Array.from($("details").querySelectorAll("details"));
      const open=notes.some(el=>!el.open);
      for(const item of notes) item.open=open;
      if(open) $("details").scrollIntoView({block:"nearest"});
      else window.scrollTo(0,0);
    }else if(visible.length){
      const amount=name==="LB"?-12:name==="RB"?12:name==="move"?value:0;
      if(amount){
        change(focus+amount);
        if(dialog.open) preview(closeup>=0?0:-1);
        else window.scrollTo(0,0);
      }else if(name==="scroll"&&!dialog.open) window.scrollBy(0,value);
    }
  }
  window.GloamGamepad({button:$("pad"),panel:$("padhelp"),status:$("padstatus"),action,stop:hidePhoto});
})();
