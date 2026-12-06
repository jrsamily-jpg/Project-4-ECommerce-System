
'use strict';
const $=s=>document.querySelector(s);
const html=s=>String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const money=cents=>new Intl.NumberFormat('en-US',{style:'currency',currency:'USD'}).format(cents/100);
const sections=['Overview','Inventory','Orders','Customers','Recommendations'];
const symbols = {
 overview:'<rect x="3" y="3" width="7" height="7" rx="1"/><rect x="14" y="3" width="7" height="7" rx="1"/><rect x="3" y="14" width="7" height="7" rx="1"/><rect x="14" y="14" width="7" height="7" rx="1"/>',
 inventory:'<path d="m3 7 9-4 9 4v10l-9 5-9-5z M3 7l9 5 9-5 M12 12v10 M7.5 5l9 5"/>',
 orders:'<path d="M5 3h14v18l-3-2-4 2-4-2-3 2z M8 8h8 M8 12h6"/>',
 customers:'<circle cx="10" cy="8" r="3.5"/><path d="M3 20v-2a7 7 0 0 1 14 0v2 M16 4a4 4 0 0 1 0 8 M19 14q3 1 3 6"/>',
 recommendations:'<circle cx="5" cy="12" r="3"/><circle cx="18" cy="5" r="3"/><circle cx="18" cy="19" r="3"/><path d="m8 11 7-5 M8 13l7 5"/>',
 alert:'<path d="m12 3 10 17H2z M12 9v5 M12 16v1"/>',
 sales:'<path d="M3 18V6h18v12z M6 9h1 M17 15h1"/><circle cx="12" cy="12" r="2.5"/>'
};
function icon(name){
 return `<svg aria-hidden="true" focusable="false" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round">${symbols[name]}</svg>`;
}
let state,section='Overview',sort='name',query='',buyerId,sourceId,graph,loadingGraph=0;
let submitForm,busy=false,retryCommand;
const product=id=>state.products.find(p=>p.id===id);
const buyer=id=>state.customers.find(c=>c.id===id);
const receiptTotal=o=>o.lines.reduce((sum,l)=>sum+l.cents*l.qty,0);
const blank=s=>`<p class="blank">${html(s)}</p>`;
const action=(key,text,id='',style='quiet')=>`<button type="button" class="${style}" data-action="${key}" data-id="${id}">${html(text)}</button>`;
const stock=p=>p.stock<state.threshold?`<span class="stocktag">${p.stock} left</span>`:`<span class="chip">${p.stock} in stock</span>`;
const productOptions=id=>state.products.map(p=>`<option value="${p.id}" ${id===p.id?'selected':''}>${html(p.name)} · #${p.id}</option>`).join('');
function notify(text,error=false){let node=$('#status');node.hidden=!text;node.textContent=text;node.className=error?'error':'';}
const storeRequest = typeof campusPagesRequest === "function" ? campusPagesRequest : fetch;
async function api(url,options){const r=await storeRequest(url,options);const data=await r.json();if(!r.ok)throw Error(data.message||'Request failed');return data;}
async function refresh(){state=await api('/api/state?sort='+sort);if(!buyer(buyerId)) buyerId=state.customers[0]?.id;if(!product(sourceId)) sourceId=product(1)?.id??state.products[0]?.id;render();if(section==='Recommendations'&&sourceId)await loadGraph();}
async function loadGraph(){
 const version=++loadingGraph;graph=null;render();
 try{const result=await api('/api/related?id='+sourceId);if(version===loadingGraph){graph=result;render();}}
 catch(error){if(version===loadingGraph)notify(error.message,true);}
}
async function mutate(command){
 if(busy)return false;
 busy=true;
 if(!retryCommand||retryCommand.command!==command)retryCommand={command,id:crypto.randomUUID()};
 try{
  const response=await storeRequest('/api/actions',{method:'POST',headers:{'X-Request-ID':retryCommand.id,'Content-Type':'text/plain'},body:command});
  const result=await response.json();retryCommand=null;
  await refresh();if(!response.ok)throw Error(result.message);
  notify(result.message.trim().split('\n')[0]);return true;
 }catch(e){notify(e.message,true);const err=$('#form .err');if(err){err.hidden=false;err.textContent=e.message;}return false;}
 finally{busy=false;}
}
function table(products,editable){
 if(!products.length)return blank('No matching products.');
 return `<div class="tablewrap"><table><thead><tr><th>Product</th><th>ID</th><th>Price</th><th>Inventory</th><th>Units sold</th>${editable?'<th>Actions</th>':''}</tr></thead><tbody>${products.map(p=>`<tr><td>${html(p.name)}</td><td>#${p.id}</td><td>${money(p.cents)}</td><td>${stock(p)}</td><td>${p.sold}</td>${editable?`<td>${action('edit','Edit',p.id,'plain')} ${action('delete','Remove',p.id,'plain danger')}</td>`:''}</tr>`).join('')}</tbody></table></div>`;
}
function overview(){
 const receipts = state.customers.flatMap(customer => customer.history);
 const revenue = receipts.reduce((sum, order) => sum + receiptTotal(order), 0);
 const low = state.products.filter(p => p.stock < state.threshold)
   .sort((a,b) => a.stock - b.stock || a.id - b.id);
 const metrics = [
   ['inventory','Products','Active catalog',state.products.length],
   ['orders','Purchases',state.queue.length+' awaiting processing',receipts.length],
   ['alert','Low stock','Below '+state.threshold+' units',low.length]
 ];
 const stockRows = low.slice(0,5).map(p => `
   <div class="row alertrow"><span class="itemicon" aria-hidden="true">${icon('inventory')}</span>
   <div class="itemname"><b>${html(p.name)}</b><small>Product #${p.id}</small></div>
   ${action('edit',p.stock+' left',p.id,'stocktag')}</div>`).join('');
 return `<div class="summary">
   <section class="salescard"><div class="salescopy"><span class="saleslabel">${icon('sales')} Gross sales</span>
   <strong>${money(revenue)}</strong><small>Average purchase <b>${money(receipts.length ? revenue/receipts.length : 0)}</b></small></div>
   <div class="coverart" aria-hidden="true"><div class="orb"></div><div class="notebook back"></div><div class="notebook front"><i class="binding"></i><i class="booklabel"></i></div><div class="pencil"></div></div></section>
   <section class="stats" aria-label="Store totals">${metrics.map(([symbol,title,detail,value])=>
     `<div class="stat"><span class="tile ${symbol}">${icon(symbol)}</span><div><b>${title}</b><small>${detail}</small></div><strong>${value}</strong></div>`).join('')}</section>
   </div>
   <div class="cols"><section class="panel sellers"><div class="panelhead"><h2>Best sellers</h2><small>Units sold</small></div>
   ${state.top.map((r,i)=>`<div class="bestseller"><span class="rank">${String(i+1).padStart(2,'0')}</span><div class="barname">${html(product(r.id).name)}</div><div class="bar"><i style="width:${100*r.score/(state.top[0].score||1)}%"></i></div><b>${r.score}</b></div>`).join('')||blank('No products yet.')}</section>
   <section class="panel"><div class="panelhead"><h2>Stock alerts</h2>${action('threshold','Set threshold')}</div>
   ${stockRows||blank('All products meet the threshold.')}${low.length>5?`<small>${low.length-5} more below threshold in inventory</small>`:''}</section></div>
   <section class="panel"><div class="panelhead"><h2>Product catalog</h2>${action('inventory','View inventory')}</div>${table(state.products.slice(0,5),false)}</section>`;
}
function inventory(){
 return `<section class="panel"><div class="toolbar"><label>Search <input id="query" placeholder="Product name or ID" value="${html(query)}"></label><label>Sort by <select id="sort">${Object.entries({name:'Name',price:'Price',stock:'Availability',sales:'Popularity'}).map(([k,v])=>`<option value="${k}" ${k===sort?'selected':''}>${v}</option>`).join('')}</select></label>${action('add','Add product','','')}</div><div id="results">${filtered()}</div></section>`;
}
function filtered(){const q=query.trim().toLowerCase();return table(state.products.filter(p=>p.name.toLowerCase().includes(q)||String(p.id)===q.replace(/^#/,'')),true);}
function orders(){
 return `<section class="panel"><div class="panelhead"><h2>Order queue (${state.queue.length})</h2><button data-action="process" ${state.queue.length?'':'disabled'}>Process next order</button></div>${state.queue.map((o,i)=>`<div class="row"><div><h3>${html(buyer(o.buyer).name)}</h3><p class="caption">${o.lines.map(l=>`${html(product(l.id)?.name??'Retired #'+l.id)} × ${l.qty}`).join(' · ')}</p></div><span class="chip">${i?'Waiting':'Next up'}</span></div>`).join('')||blank('No orders waiting. Create a new order to start a basket.')}</section>`;
}
function customers(){
 let c=buyer(buyerId);
 return `<section class="panel"><div class="panelhead"><h2>Customers (${state.customers.length})</h2>${action('customer','Add customer')}</div><div class="customerlist">${state.customers.map(u=>`<button class="quiet" aria-pressed="${u.id===buyerId}" data-action="buyer" data-id="${u.id}">${html(u.name)}</button>`).join('')}</div></section>${c?`<section class="panel"><div class="panelhead"><h2>${html(c.name)}’s purchases</h2><small>Customer #${c.id}</small></div>${c.history.map((o,i)=>`<div class="receipt"><div class="split"><b>Purchase ${i+1}</b><b>${money(receiptTotal(o))}</b></div>${o.lines.map(l=>`<p>${html(l.name)} × ${l.qty} · ${money(l.cents)} each</p>`).join('')}</div>`).reverse().join('')||blank('No completed purchases yet.')}</section>`:''}`;
}
function recommendations(){
 return `<section class="panel"><div class="toolbar"><label>Selected product <select id="source">${productOptions(sourceId)}</select></label></div>${!sourceId?blank('Add a product to explore its relationships.'):!graph?blank('Loading relationships…'):`<div class="cols"><div><h2>Recommended products</h2>${graph.ranked.map(r=>`<div class="row"><b>${html(product(r.id).name)}</b><span class="chip">${r.score} points</span></div>`).join('')||blank('No related products in stock.')}</div><div><h2>Purchased together</h2>${graph.pairs.map(r=>`<div class="row"><b>${html(product(r.id).name)}</b><span>${r.count} ${r.count===1?'basket':'baskets'}</span></div>`).join('')||blank('No shared baskets yet.')}</div></div><h2>Graph traversal</h2>${['bfs','dfs'].map(k=>`<p class="caption"><b>${k.toUpperCase()}</b> · ${graph[k].map(id=>html(product(id).name)).join(' → ')}</p>`).join('')}`}</section>`;
}
function render(){
 $('h1').textContent=section==='Overview'?'Store overview':section;document.title=section+' · Campus Store';
 $('nav').innerHTML=sections.map(s=>`<button class="navbtn ${s===section?'active':''}" ${s===section?'aria-current="page"':''} data-section="${s}"><span aria-hidden="true" class="navicon">${icon(s.toLowerCase())}</span>${s}</button>`).join('');
 $('#content').innerHTML=({Overview:overview,Inventory:inventory,Orders:orders,Customers:customers,Recommendations:recommendations})[section]();
}
function go(s){section=s;graph=null;++loadingGraph;notify('');render();if(s==='Recommendations'&&sourceId)loadGraph();}
function dialog(title,body,submit,onSubmit){
 $('#dialogTitle').textContent=title;
 $('#form').innerHTML=`<p class="err" role="alert" hidden></p>${body}<div class="actions"><button type="submit">${submit}</button>${action('cancel','Cancel')}</div>`;
 submitForm=onSubmit;$('#modal').showModal();
}
function field(label,name,value='',type='text',attrs=''){return `<label>${label}<input required name="${name}" type="${type}" value="${html(value)}" ${attrs}></label>`;}
const intField=(label,key,value,min=0)=>field(label,key,value,'number',`step="1" min="${min}" max="2147483647"`);
function edit(p){
 dialog(p?'Edit product':'Add product',intField('Product ID','id',p?.id??'',1)+field('Product name','name',p?.name??'','text','maxlength="128"')+field('Price ($)','price',p?(p.cents/100).toFixed(2):'','number','step=".01" min="0" max="21474836.47"')+intField('Units in stock','stock',p?.stock??''),'Save product',f=>mutate(`${p?'update':'add'} ${f.get('id')} ${Math.round(Number(f.get('price'))*100)} ${f.get('stock')} ${f.get('name').trim()}`));
 if(p)$('#form [name=id]').readOnly=true;
}
function basketLine(){return `<div class="basketline"><select aria-label="Basket product" name="product">${productOptions()}</select><input required aria-label="Quantity" name="quantity" type="number" min="1" max="2147483647" step="1" value="1">${action('drop','Remove','','plain')}</div>`;}
function newOrder(){
 if(!state?.products.length||!state.customers.length){notify('Add a customer and a product before creating an order.',true);return;}
 dialog('New order',`<label>Customer<select name="buyer">${state.customers.map(c=>`<option value="${c.id}">${html(c.name)}</option>`).join('')}</select></label><label>Basket items</label><div id="basket">${basketLine()}</div>${action('line','Add item')}`,'Queue order',f=>mutate('order '+f.get('buyer')+' '+f.getAll('product').map((p,i)=>p+' '+f.getAll('quantity')[i]).join(' ')));
}
$('#newOrder').onclick=newOrder;$('#close').onclick=()=>$('#modal').close();
$('#form').onsubmit=async e=>{e.preventDefault();if(busy)return;const ok=await submitForm(new FormData(e.target));if(ok)$('#modal').close();};
document.addEventListener('click',async e=>{
 const b=e.target.closest('button');if(!b||!state)return;
 if(b.dataset.section)return go(b.dataset.section);
 const id=Number(b.dataset.id),p=product(id);
 switch(b.dataset.action){
 case 'cancel':$('#modal').close();break;
 case 'inventory':go('Inventory');break;
 case 'add':edit();break;
 case 'edit':edit(p);break;
 case 'delete':dialog('Remove product',`<p>Remove <b>${html(p.name)}</b> from inventory? Previous receipts keep their purchase details.</p>`,'Remove product',()=>mutate('remove '+id));break;
 case 'threshold':dialog('Stock alert threshold',intField('Alert below this many units','limit',state.threshold),'Save threshold',f=>mutate('threshold '+f.get('limit')));break;
 case 'buyer':buyerId=id;render();break;
 case 'customer':dialog('Add customer',intField('Customer ID','id','',1)+field('Name','name','','text','maxlength="128"'),'Add customer',f=>mutate(`customer ${f.get('id')} ${f.get('name').trim()}`));break;
 case 'process':await mutate('process');break;
 case 'line':$('#basket').insertAdjacentHTML('beforeend',basketLine());break;
 case 'drop':if($('#basket').children.length>1)b.parentElement.remove();break;
 }
});
document.addEventListener('input',e=>{if(e.target.id==='query'){query=e.target.value;$('#results').innerHTML=filtered();}});
document.addEventListener('change',async e=>{try{if(e.target.id==='sort'){sort=e.target.value;await refresh();}if(e.target.id==='source'){sourceId=Number(e.target.value);await loadGraph();}}catch(err){notify(err.message,true);}});
refresh().catch(e=>notify('Could not load the store. '+e.message,true));

