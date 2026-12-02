import React, {useEffect,useState} from 'react';
const metrics = [['rx','rssi','RX RSSI (dBm)'],['rx','delay_ms','RX delay (ms)'],['rx','delay_hp_ms','High precision delay (ms)'],['rx','hops','Hops'],['rx','tx_power','RX TX power'],['neighbor','norm_rssi','Neighbor normalized RSSI'],['neighbor','link_reliability','Link reliability (raw)'],['neighbor','cost','Neighbor cost'],['route','cost','Route cost'],['route','channel','Route channel']];
function Graph({rows,metric}) {
 const [group,key,label]=metric;
 const points=rows.map(r=>[Date.parse(r.received_at),r.payload[group]?.[key]]);
 const valid=points.filter(p=>Number.isFinite(p[1]));
 if(!valid.length)return <div className="wp-chart"><strong>{label}</strong><p>No measurements</p></div>;
 const lo=Math.min(...valid.map(p=>p[1])),hi=Math.max(...valid.map(p=>p[1]));
 const t0=points[0][0],t1=points.at(-1)[0];
 const x=t=>65+ (t-t0)/(t1-t0||1)*475, y=v=>20+(hi===lo?0.5:(hi-v)/(hi-lo))*110;
 let path='',start=true; for(const [t,v] of points){if(!Number.isFinite(v)){start=true;continue;}path+=`${start?'M':'L'}${x(t)},${y(v)} `;start=false;}
 return <div className="wp-chart"><strong>{label}</strong><p>Latest available: {valid.at(-1)[1].toFixed(2)}</p><svg viewBox="0 0 560 165" role="img" aria-label={label}><path d="M65 20V130H540" stroke="currentColor" opacity=".5" fill="none"/><text x="5" y="24" fill="currentColor" fontSize="11">{hi.toFixed(1)}</text><text x="5" y="130" fill="currentColor" fontSize="11">{lo.toFixed(1)}</text><path d={path} stroke="#42d9b0" strokeWidth="2" fill="none"/>{valid.length===1&&<circle cx={x(valid[0][0])} cy={y(valid[0][1])} r="4" fill="#42d9b0"/>}<text x="65" y="151" fill="currentColor" fontSize="10">{new Date(t0).toLocaleString()}</text><text x="540" y="151" textAnchor="end" fill="currentColor" fontSize="10">{new Date(t1).toLocaleString()}</text></svg></div>;
}
export default function WirepasMetrics(){
 const [nodes,setNodes]=useState([]),[node,setNode]=useState(''),[hours,setHours]=useState(1),[rows,setRows]=useState([]),[error,setError]=useState('');
 useEffect(()=>{let active=true; async function refresh(){try{let r=await fetch('/api/nodes');if(!r.ok)throw Error('Database API unavailable');let n=await r.json();if(active){setNodes(n);setNode(v=>v||String(n[0]??''));}}catch(e){if(active)setError(e.message);}}refresh();let id=setInterval(refresh,10000);return()=>{active=false;clearInterval(id);};},[]);
 useEffect(()=>{let active=true;setRows([]);if(!node)return;async function refresh(){try{let r=await fetch(`/api/metrics?node=${encodeURIComponent(node)}&hours=${hours}`);if(!r.ok)throw Error('Metrics API unavailable');let data=await r.json();if(active){setRows(data);setError('');}}catch(e){if(active)setError(e.message);}}refresh();let id=setInterval(refresh,10000);return()=>{active=false;clearInterval(id);};},[node,hours]);
 return <section className="dark-page wp-page"><h2>Wirepas network metrics</h2><p>Database history · refreshes every 10 seconds · gateway receipt time</p><div className="wp-controls"><label>Node <select value={node} onChange={e=>setNode(e.target.value)}><option value="">Select node</option>{nodes.map(n=><option key={n} value={n}>{n}</option>)}</select></label><label>Range <select value={hours} onChange={e=>setHours(Number(e.target.value))}>{[[1,'1 hour'],[6,'6 hours'],[24,'24 hours'],[168,'7 days']].map(([v,l])=><option key={v} value={v}>{l}</option>)}</select></label></div>{error&&<p role="alert">{error} — displayed readings may be stale.</p>}<p>{rows.length} reports (maximum 20,000; first part only). RX values describe the last received message at the node.</p><div className="wp-grid">{metrics.map(m=><Graph key={m.join('.')} rows={rows} metric={m}/>)}</div></section>;
}
