(function(root){
 class Receiver {
  constructor(){this.reset()}
  reset(){this.seq=null;this.mask=0;this.source=0;this.data=new Uint8Array(64);this.received=0;this.missing=0;this.bad=0;this.last=null;this.complete=false}
  push(v,now){
   if(v.byteLength!==20||v.getUint8(0)!==2||v.getUint8(2)>3||v.getUint8(3)>1){this.bad++;return null}
   const s=v.getUint8(1),p=v.getUint8(2),source=v.getUint8(3);
   if(this.last!==null&&now-this.last>1000){this.seq=null;this.mask=0;this.complete=false}
   if(this.seq===null||s!==this.seq){
    if(this.seq!==null){const delta=(s-this.seq+256)%256;if(delta>127){this.bad++;return null}this.missing+=delta-1+(this.complete?0:1)}
    this.seq=s;this.mask=0;this.complete=false;this.source=source;
   }
   if(source!==this.source){this.bad++;return null}
   if(this.complete||(this.mask&(1<<p)))return null;
   for(let j=0;j<16;j++)this.data[p*16+j]=v.getUint8(4+j);
   this.mask|=1<<p;this.last=now;
   if(this.mask!==15)return null;
   this.complete=true;this.received++;return {bands:this.data.slice(),live:!!this.source};
  }
 }
 function weights(bands,floor,span,mode,prev){
  let a=Array.from(bands,(b,i)=>{const v=Math.max(0,Math.min(1,(b-floor)/span));return mode==='transient'?Math.max(0,v-(prev?.[i]??v))*1.5:v});
  let w=a.map(v=>v*v),norm=Math.max(2,w.reduce((s,v)=>s+v,0));return {levels:a,gains:w.map(v=>.8*v/norm),base:Array.from(bands,b=>Math.max(0,Math.min(1,(b-floor)/span)))};
 }
 const api={Receiver,weights};if(typeof module!=='undefined')module.exports=api;else root.SDR=api;
})(globalThis);