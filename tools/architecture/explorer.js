"use strict";
(() => {
  const model = JSON.parse(document.getElementById("model").textContent);
  const $ = id => document.getElementById(id);
  const nodes = new Map(model.nodes.map(n => [n.id, n]));
  const views = new Map(model.views.map(v => [v.id, v]));
  const children = id => model.nodes.filter(n => n.parent === id);
  const statuses = new Set(["implemented", "planned", "exploratory"]);
  const colors = {implemented:"#5bc8a2", planned:"#7baaff", exploratory:"#e9b66c"};
  const fills = {implemented:"#16352f", planned:"#1d304e", exploratory:"#382d23"};
  const kinds = {
    depends:"depends on", owns:"owns", lifetime:"outlives", calls:"calls",
    data:"passes data to", builds:"builds", verifies:"verifies", deploys:"deploys to"
  };
  const allKinds = Object.keys(kinds);
  const history = [];
  let state = {mode:"view", id:"architecture"};
  let selected = null;
  let labels = false;
  let graphIds = [];
  let lastTap = {id:null, time:0};
  // Layout choices belong to a view (including drill-down and focus views).
  // Coordinates and viewport additionally belong to its exact status-filter combination.
  const layoutChoices = new Map();
  const layoutCache = new Map();
  let displayedGraph = null;
  let rememberLayout = $("remember-layout").checked;

  function el(tag, text, cls) {
    const n = document.createElement(tag);
    if (text !== undefined) n.textContent = text;
    if (cls) n.className = cls;
    return n;
  }
  function button(text, action, cls) {
    const b = el("button", text, cls);
    b.type = "button";
    b.addEventListener("click", action);
    return b;
  }
  function dot(status) { return el("span", undefined, "dot " + status); }
  function statusLine(status) {
    const span = el("span", undefined, "status");
    span.append(dot(status), document.createTextNode(status));
    return span;
  }
  function nodeButton(n, action) {
    const b = button("", action);
    b.append(dot(n.status), el("span", n.name));
    if (children(n.id).length) b.append(el("span", String(children(n.id).length), "child-count"));
    return b;
  }
  function link(path) {
    const a = el("a", path, "source");
    const type = model.directories.includes(path) ? "/tree/" : "/blob/";
    a.href = model.repository + type + model.snapshot + "/" +
      path.split("/").map(encodeURIComponent).join("/");
    a.target = "_blank";
    a.rel = "noopener noreferrer";
    return a;
  }
  const rev = $("revision");
  rev.textContent = model.snapshot.slice(0, 10);
  rev.href = model.repository + "/commit/" + model.snapshot;
  $("progress").textContent = "M2 · " + model.objectives.filter(o => o.done).length + "/" + model.objectives.length;

  const cy = cytoscape({
    container: $("graph"),
    minZoom: 0.04, maxZoom: 3, boxSelectionEnabled: false,
    style: [
      {selector:"node", style:{
        "label":"data(name)", "color":"#eaf1f9", "text-wrap":"wrap",
        "text-max-width":156, "font-size":12, "font-weight":600,
        "text-valign":"center", "text-halign":"center",
        "width":174, "height":57, "shape":"round-rectangle",
        "background-color":"data(fill)", "border-color":"data(color)",
        "border-width":1.5, "text-outline-width":0
      }},
      {selector:"node[children > 0]", style:{"border-width":3}},
      {selector:'node[status = "planned"]', style:{"border-style":"dashed"}},
      {selector:'node[status = "exploratory"]', style:{"border-style":"dotted"}},
      {selector:"edge", style:{
        "width":1.3,"curve-style":"bezier","target-arrow-shape":"triangle",
        "line-color":"#637e93","target-arrow-color":"#637e93","arrow-scale":0.9,
        "line-opacity":0.8,"font-size":10,"color":"#e1ebf5",
        "text-background-color":"#101a27","text-background-opacity":0.95,
        "text-background-padding":3,"text-rotation":"autorotate",
        "text-wrap":"wrap","text-max-width":110
      }},
      {selector:'edge[status = "planned"]',style:{"line-style":"dashed","line-color":"#7baaff","target-arrow-color":"#7baaff"}},
      {selector:'edge[status = "exploratory"]',style:{"line-style":"dotted","line-color":"#e9b66c","target-arrow-color":"#e9b66c"}},
      {selector:"edge.show-label",style:{"label":"data(label)"}},
      {selector:".dimmed",style:{"opacity":0.16}},
      {selector:"node.highlighted",style:{"border-width":3,"border-color":"#d0e1fa"}},
      {selector:"edge.highlighted",style:{"width":2.5,"line-opacity":1}},
      {selector:"node:selected",style:{"border-color":"#fff","border-width":3}},
      {selector:"edge:selected",style:{"width":3,"line-opacity":1}}
    ]
  });

  function descriptor() {
    if (state.mode === "view") {
      const v = views.get(state.id);
      return {title:v.name, summary:v.summary, ids:v.nodes, kinds:v.kinds};
    }
    const n = nodes.get(state.id);
    if (state.mode === "group") {
      return {title:n.name, summary:n.summary, ids:children(n.id).map(c => c.id), kinds:allKinds};
    }
    const adjacent = model.edges.filter(e => e.source === n.id || e.target === n.id);
    return {title:n.name + " · connections", summary:"Direct incoming and outgoing relationships across subsystems.",
      ids:[n.id, ...new Set(adjacent.map(e => e.source === n.id ? e.target : e.source))], kinds:allKinds};
  }
  function change(next, selectId = null) {
    history.push({state:{...state}, selected});
    state = next;
    selected = selectId;
    render();
    if (selectId) chooseNode(selectId);
  }
  function reveal(id) {
    const n = nodes.get(id);
    if (!statuses.has(n.status)) {
      statuses.add(n.status);
      document.querySelector('#filters input[value="' + n.status + '"]').checked = true;
    }
    if (graphIds.includes(id)) { chooseNode(id); return; }
    if (id === model.root) { change({mode:"group",id},id); return; }
    change({mode:"group",id:n.parent},id);
  }
  function drill(id) { change({mode:"group",id},id); }
  function focus(id) { change({mode:"focus",id},id); }
  function graphFit() {
    if (cy.nodes().length) { cy.fit(cy.elements(), 42); if (cy.zoom() > 1.2) {cy.zoom(1.2);cy.center();} }
  }
  function viewKey() {
    return state.mode + ":" + state.id;
  }
  function graphKey() {
    return viewKey() + "|" + [...statuses].sort().join(",");
  }
  function recommendedLayout() {
    if (state.mode === "focus") return "focus";
    if (state.mode === "group") return "force";
    switch (state.id) {
      case "dependencies": case "execution": case "data": return "horizontal";
      case "ownership": case "deployment": return "vertical";
      case "roadmap": return "grouped";
      default: return "force";
    }
  }
  function currentLayout() {
    return layoutChoices.get(viewKey()) || recommendedLayout();
  }
  function updateLayoutControls() {
    const select = $("layout-select");
    // The incoming/outgoing layout requires a distinguished component.
    select.querySelector('option[value="focus"]').disabled = state.mode !== "focus";
    select.value = currentLayout();
    $("relayout").disabled = cy.nodes().empty();
    $("fit").disabled = cy.nodes().empty();
  }
  function snapshotLayout(algorithm) {
    return {
      positions: new Map(cy.nodes().map(n => [n.id(), {...n.position()}])),
      zoom: cy.zoom(),
      pan: {...cy.pan()},
      algorithm
    };
  }
  function saveDisplayedLayout() {
    // Navigation changes state before render(); use the identity of the graph
    // still on screen rather than the newly selected view or filter.
    if (rememberLayout && displayedGraph && cy.nodes().nonempty()) {
      layoutCache.set(displayedGraph.key, snapshotLayout(displayedGraph.algorithm));
    }
  }
  function forgetViewLayouts() {
    const prefix = viewKey() + "|";
    for (const key of layoutCache.keys()) {
      if (key.startsWith(prefix)) layoutCache.delete(key);
    }
  }
  function restoreLayout() {
    if (!rememberLayout) return false;
    const saved = layoutCache.get(graphKey());
    if (!saved || saved.algorithm !== currentLayout() ||
        cy.nodes().some(n => !saved.positions.has(n.id()))) return false;
    cy.layout({name:"preset",fit:false,positions:n=>saved.positions.get(n.id())}).run();
    cy.viewport({zoom:saved.zoom,pan:saved.pan});
    return true;
  }
  const byModelOrder = (a,b) => graphIds.indexOf(a.id()) - graphIds.indexOf(b.id());
  function gridLayout() {
    const num = cy.nodes().length;
    const cols = Math.max(1, Math.min(num, Math.ceil(Math.sqrt(num * 1.35))));
    cy.layout({name:"grid",cols,fit:false,avoidOverlap:true,avoidOverlapPadding:42,
      condense:true,spacingFactor:1.15,sort:byModelOrder}).run();
  }
  function subsystem(id) {
    let n = nodes.get(id);
    while (n.parent && n.parent !== model.root) n = nodes.get(n.parent);
    return n.id;
  }
  function groupedPositions() {
    // Pack clusters as separate blocks without introducing synthetic model nodes.
    const groups = new Map();
    for (const id of graphIds) {
      const key = subsystem(id);
      if (!groups.has(key)) groups.set(key, []);
      groups.get(key).push(id);
    }
    const blocks = [...groups.values()].map(ids=>({
      ids, cols:Math.min(3,Math.ceil(Math.sqrt(ids.length)))
    }));
    const perRow = Math.max(1, Math.ceil(Math.sqrt(blocks.length)));
    const positions = new Map();
    let y = 0;
    for (let i = 0; i < blocks.length; i += perRow) {
      const row = blocks.slice(i, i + perRow);
      let x = 0;
      let height = 0;
      for (const block of row) {
        block.ids.forEach((id,j)=>positions.set(id,{
          x:x+(j%block.cols)*240, y:y+Math.floor(j/block.cols)*105
        }));
        x += block.cols*240 + 130;
        height = Math.max(height, Math.ceil(block.ids.length/block.cols)*105);
      }
      y += height + 120;
    }
    return positions;
  }
  function focusedPositions() {
    const centre = cy.getElementById(state.id);
    if (centre.empty()) return null;
    const incoming = [], outgoing = [], mutual = [];
    for (const id of graphIds) {
      if (id === state.id) continue;
      const intoCentre = centre.incomers("node").some(n=>n.id()===id);
      const fromCentre = centre.outgoers("node").some(n=>n.id()===id);
      // Reciprocal relationships (or neighbours whose edges are filtered out)
      // get their own row rather than an arbitrary side.
      if (intoCentre === fromCentre) mutual.push(id);
      else (intoCentre ? incoming : outgoing).push(id);
    }
    const positions = new Map([[state.id,{x:0,y:0}]]);
    function side(ids, direction) {
      for (let i=0; i<ids.length; i+=7) {
        const column = ids.slice(i,i+7);
        column.forEach((id,j)=>positions.set(id,{
          x:direction*(345+Math.floor(i/7)*265), y:(j-(column.length-1)/2)*105
        }));
      }
    }
    side(incoming,-1);
    side(outgoing,1);
    const sideHeight = Math.max(Math.min(incoming.length,7), Math.min(outgoing.length,7));
    mutual.forEach((id,j)=>positions.set(id,{
      x:(j%5-(Math.min(mutual.length,5)-1)/2)*240,
      y:Math.max(170,sideHeight*55+125)+Math.floor(j/5)*105
    }));
    return positions;
  }
  function presetLayout(positions) {
    cy.layout({name:"preset",fit:false,positions:n=>positions.get(n.id())}).run();
  }
  function spreadForceLayout() {
    // CoSE treats relationships as springs, but can leave near-overlapping
    // rectangles. Keep its topology and separate the actual node rectangles.
    const box = cy.nodes().boundingBox();
    const rotate = box.h > box.w*1.25 && cy.width() >= cy.height();
    const placed = cy.nodes().map(n=>{
      const p = n.position();
      return {id:n.id(),x:rotate?-p.y:p.x,y:rotate?p.x:p.y,
        w:n.outerWidth(),h:n.outerHeight()};
    });
    const padding = 32;
    // Bounded pairwise relaxation is inexpensive for our small subgraphs.
    for (let iteration=0; iteration<100; ++iteration) {
      let changed = false;
      for (let i=0; i<placed.length; ++i) {
        for (let j=i+1; j<placed.length; ++j) {
          const a=placed[i], b=placed[j], dx=b.x-a.x, dy=b.y-a.y;
          const overlapX=(a.w+b.w)/2+padding-Math.abs(dx);
          const overlapY=(a.h+b.h)/2+padding-Math.abs(dy);
          if (overlapX<=0 || overlapY<=0) continue;
          if (overlapX<overlapY) {
            const shift=(overlapX/2+0.01)*(dx<0?-1:1);
            a.x-=shift; b.x+=shift;
          } else {
            const shift=(overlapY/2+0.01)*(dy<0?-1:1);
            a.y-=shift; b.y+=shift;
          }
          changed=true;
        }
      }
      if (!changed) break;
    }
    // If relaxation has not fully converged, scale by the smallest uniform
    // factor that separates every pair on at least one axis.
    let scale=1;
    for (let i=0; i<placed.length; ++i) {
      for (let j=i+1; j<placed.length; ++j) {
        const a=placed[i],b=placed[j];
        scale=Math.max(scale,Math.min(
          ((a.w+b.w)/2+padding)/Math.abs(a.x-b.x),
          ((a.h+b.h)/2+padding)/Math.abs(a.y-b.y)));
      }
    }
    if (!Number.isFinite(scale) || scale>3) {gridLayout();return;}
    presetLayout(new Map(placed.map(p=>[p.id,{x:p.x*scale,y:p.y*scale}])));
  }
  function layoutGraph(fresh = false) {
    if (cy.nodes().empty()) return;
    const algorithm = currentLayout();
    const num = cy.nodes().length;
    // All layouts finish synchronously with animation disabled. Re-layout may
    // use a different force-directed seed; other algorithms are deterministic.
    if (algorithm === "force" && cy.edges().nonempty() && num > 1) {
      gridLayout();
      cy.layout({name:"cose",fit:false,animate:false,randomize:fresh,
        nodeDimensionsIncludeLabels:true,componentSpacing:100,
        nodeRepulsion:()=>18000,nodeOverlap:18,idealEdgeLength:()=>190,
        edgeElasticity:()=>100,gravity:0.25,numIter:1200}).run();
      spreadForceLayout();
    } else if ((algorithm === "horizontal" || algorithm === "vertical") && cy.edges().nonempty()) {
      cy.layout({name:"breadthfirst",fit:false,animate:false,directed:true,
        direction:algorithm==="horizontal"?"rightward":"downward",
        avoidOverlap:true,nodeDimensionsIncludeLabels:true,spacingFactor:1.8,
        grid:false}).run();
      // Breadthfirst uses uniform spacing based on the widest node.
      // Our rectangles are much wider than tall; use that space efficiently.
      const horizontal = algorithm === "horizontal";
      cy.nodes().positions(n=>{
        const p=n.position();
        return {x:p.x*(horizontal?1:0.8),y:p.y*(horizontal?0.35:0.48)};
      });
    } else if (algorithm === "radial") {
      cy.layout({name:"concentric",fit:false,animate:false,avoidOverlap:true,
        nodeDimensionsIncludeLabels:true,minNodeSpacing:55,
        concentric:n=>state.mode==="focus"?(n.id()===state.id?2:1):n.degree(),
        levelWidth:()=>1}).run();
    } else if (algorithm === "grouped") {
      presetLayout(groupedPositions());
    } else if (algorithm === "focus" && state.mode === "focus") {
      const positions = focusedPositions();
      if (positions) presetLayout(positions); else gridLayout();
    } else {
      // No edges: a force-directed or layered layout has no useful topology.
      gridLayout();
    }
    graphFit();
  }
  function renderCrumbs() {
    const c = $("crumbs");
    c.replaceChildren(button("CylinderBank", () => change({mode:"view",id:"architecture"})));
    if (state.mode === "view") {
      if (state.id !== "architecture") c.append(el("span","/"),el("span",views.get(state.id).name));
      return;
    }
    const lineage = [];
    let n = nodes.get(state.id);
    while (n && n.id !== model.root) { lineage.unshift(n); n = nodes.get(n.parent); }
    for (const item of lineage) {
      c.append(el("span","/"), children(item.id).length
        ? button(item.name, () => drill(item.id)) : el("span",item.name));
    }
    if (state.mode === "focus") c.append(el("span","/ connections"));
  }
  function render() {
    saveDisplayedLayout();
    const d = descriptor();
    graphIds = d.ids.filter(id => statuses.has(nodes.get(id).status));
    const included = new Set(graphIds);
    const edgeRows = model.edges.filter(e => included.has(e.source) && included.has(e.target) &&
      d.kinds.includes(e.kind) && statuses.has(e.status) &&
      (state.mode !== "focus" || e.source === state.id || e.target === state.id));
    cy.elements().remove();
    cy.add([
      ...graphIds.map(id => {const n = nodes.get(id);return {group:"nodes",data:{
        id,name:n.name,status:n.status,color:colors[n.status],fill:fills[n.status],children:children(id).length
      }};}),
      ...edgeRows.map(e => ({group:"edges",data:{...e,id:"edge-"+model.edges.indexOf(e)}}))
    ]);
    cy.edges().toggleClass("show-label", labels);
    $("view-title").textContent = d.title;
    $("view-summary").textContent = d.summary;
    $("empty").hidden = graphIds.length !== 0;
    $("graph-count").textContent = graphIds.length + " components · " + edgeRows.length + " relationships";
    $("node-count").textContent = graphIds.length;
    $("back").disabled = history.length === 0;
    $("roadmap").hidden = !(state.mode === "view" && state.id === "roadmap");
    document.querySelectorAll("#views button").forEach(b => b.classList.toggle("active", state.mode === "view" && state.id === b.dataset.view));
    renderCrumbs();
    const list = $("component-list");
    list.replaceChildren(...graphIds.map(id => {
      const b = nodeButton(nodes.get(id), () => chooseNode(id));b.dataset.node = id;return b;
    }));
    if (!graphIds.length) list.append(el("p","No matching components."));
    renderRoadmap();
    displayedGraph = {key:graphKey(),algorithm:currentLayout()};
    updateLayoutControls();
    if (!restoreLayout()) layoutGraph();
    if (selected && statuses.has(nodes.get(selected).status)) chooseNode(selected);
    else { selected = null; renderDefault(); }
  }
  function clearHighlight() {
    cy.elements().removeClass("dimmed highlighted");
    cy.elements().unselect();
    cy.edges().toggleClass("show-label",labels);
    document.querySelectorAll("#component-list button").forEach(b => b.classList.remove("active"));
  }
  function chooseNode(id) {
    selected = id;
    clearHighlight();
    const graphNode = cy.getElementById(id);
    if (graphNode.length) {
      const near = graphNode.closedNeighborhood();
      cy.elements().not(near).addClass("dimmed");
      near.addClass("highlighted");
      graphNode.select();
      graphNode.connectedEdges().addClass("show-label");
    }
    document.querySelectorAll("#component-list button").forEach(b => b.classList.toggle("active",b.dataset.node===id));
    showNode(nodes.get(id));
  }
  function renderDefault() {
    const panel = $("detail");
    panel.replaceChildren(el("h2","Explore the architecture"),el("p",
      "Select a component or relationship to examine its responsibilities, evidence and dependencies. A thicker node border means it has children."));
    panel.append(el("h3","Relationship directions"));
    const list=el("ul");
    for (const [kind,meaning] of Object.entries(kinds)) list.append(el("li",kind + " — source " + meaning + " target"));
    panel.append(list,el("h3","Model status"),el("p","Implemented describes the pinned main revision. Planned is roadmap work; exploratory is a possibility, not a commitment. Status applies to both components and relationships."));
  }
  function section(panel,title,items,makeItem) {
    if (!items.length) return;
    panel.append(el("h3",title));
    const list = el("ul");
    for (const item of items) { const li=el("li");li.append(makeItem(item));list.append(li); }
    panel.append(list);
  }
  function showNode(n) {
    const panel = $("detail");
    panel.replaceChildren(statusLine(n.status),el("h2",n.name),el("p",n.summary));
    const actions=el("div",undefined,"detail-actions");
    if (children(n.id).length) actions.append(button("Drill down",()=>drill(n.id)));
    actions.append(button("Focus connections",()=>focus(n.id)));
    if (n.parent) actions.append(button("Parent",()=>drill(n.parent)));
    panel.append(actions);
    section(panel,"Invariants / considerations",n.invariants,s=>document.createTextNode(s));
    section(panel,"Source / evidence",n.sources,link);
    section(panel,"Tests",n.tests,link);
    section(panel,"ADRs",n.adrs,link);
    section(panel,"Roadmap",n.milestones,id=>{
      const o=model.objectives.find(o=>o.id===id);
      return document.createTextNode(o ? id+" — "+o.title+" ("+(o.done?"checked":"pending")+")" : id);
    });
    const childNodes=children(n.id);
    if(childNodes.length) {
      panel.append(el("h3","Children ("+childNodes.length+")"));
      const list=el("div",undefined,"child-list");
      for(const c of childNodes) list.append(nodeButton(c,()=>reveal(c.id)));
      panel.append(list);
    }
    const related=model.edges.filter(e=>e.source===n.id||e.target===n.id);
    if(related.length) {
      panel.append(el("h3","Relationships ("+related.length+")"));
      const list=el("div",undefined,"relations");
      for(const e of related) {
        const outgoing=e.source===n.id, target=nodes.get(outgoing?e.target:e.source);
        const box=el("div",undefined,"relation");
        box.append(button((outgoing?"→ ":"← ")+target.name,()=>reveal(target.id)),
          el("p",e.kind+" · "+e.label),statusLine(e.status));
        list.append(box);
      }
      panel.append(list);
    }
  }
  function chooseEdge(edge) {
    selected=null;clearHighlight();
    cy.elements().not(edge.union(edge.connectedNodes())).addClass("dimmed");
    edge.union(edge.connectedNodes()).addClass("highlighted");
    edge.select().addClass("show-label");
    const e=edge.data(), panel=$("detail");
    panel.replaceChildren(statusLine(e.status),el("h2",e.kind),el("p",e.label));
    panel.append(el("h3","Source"),nodeButton(nodes.get(e.source),()=>reveal(e.source)),
      el("p",kinds[e.kind]),el("h3","Target"),nodeButton(nodes.get(e.target),()=>reveal(e.target)));
    panel.append(el("p","Direction: "+nodes.get(e.source).name+" "+kinds[e.kind]+" "+nodes.get(e.target).name+"."));
  }
  function renderRoadmap() {
    const root=$("objective-list");
    root.replaceChildren();
    for(const o of model.objectives) {
      const item=el("div",undefined,"objective"+(o.done?" done":""));
      if(!o.nodes.some(id=>statuses.has(nodes.get(id).status))) item.classList.add("filtered");
      const inner=el("div");inner.append(el("h3",o.id+" · "+o.title));
      for(const id of o.nodes) inner.append(button(nodes.get(id).name,()=>reveal(id)));
      item.append(el("span",o.done?"✓ Done":"○ Pending","state"),inner);root.append(item);
    }
  }

  for(const v of model.views) {
    const b=button(v.name,()=>change({mode:"view",id:v.id}));b.dataset.view=v.id;$("views").append(b);
  }
  document.querySelectorAll("#filters input").forEach(input=>input.addEventListener("change",()=>{
    if(input.checked) statuses.add(input.value);else statuses.delete(input.value);render();
  }));
  $("search").addEventListener("input",()=>{
    const q=$("search").value.trim().toLowerCase(), out=$("search-results");
    out.replaceChildren();out.hidden=!q;if(!q)return;
    const matches=model.nodes.filter(n=>[n.name,n.id,n.summary,n.status,...n.sources,...n.tests,...n.adrs,
      ...n.invariants,...n.milestones,...model.objectives.filter(o=>o.nodes.includes(n.id)).map(o=>o.title)]
      .join(" ").toLowerCase().includes(q));
    if(!matches.length) out.append(el("p","No matching components."));
    for(const n of matches) out.append(nodeButton(n,()=>{
      $("search").value="";out.hidden=true;reveal(n.id);
    }));
  });
  $("search").addEventListener("keydown",e=>{
    if(e.key==="Escape") {$("search").value="";$("search-results").hidden=true;}
    if(e.key==="Enter") {const first=$("search-results").querySelector("button");if(first&&!$("search-results").hidden)first.click();}
  });
  $("back").addEventListener("click",()=>{
    const prev=history.pop();if(prev){state=prev.state;selected=prev.selected;render();}
  });
  function zoom(factor) {
    cy.zoom({level:Math.min(cy.maxZoom(),Math.max(cy.minZoom(),cy.zoom()*factor)),
      renderedPosition:{x:cy.width()/2,y:cy.height()/2}});
  }
  $("zoom-in").addEventListener("click",()=>zoom(1.25));
  $("zoom-out").addEventListener("click",()=>zoom(0.8));
  $("fit").addEventListener("click",()=>{cy.resize();graphFit();});
  $("layout-select").addEventListener("change",()=>{
    const algorithm = $("layout-select").value;
    if (algorithm === "focus" && state.mode !== "focus") {
      updateLayoutControls();return;
    }
    forgetViewLayouts();
    layoutChoices.set(viewKey(),algorithm);
    displayedGraph.algorithm = algorithm;
    layoutGraph();
  });
  $("relayout").addEventListener("click",()=>{
    layoutCache.delete(graphKey());
    layoutGraph(true);
  });
  $("reset-layout").addEventListener("click",()=>{
    forgetViewLayouts();
    layoutChoices.delete(viewKey());
    displayedGraph.algorithm = currentLayout();
    updateLayoutControls();
    layoutGraph();
  });
  $("remember-layout").addEventListener("change",()=>{
    rememberLayout = $("remember-layout").checked;
    if (!rememberLayout) layoutCache.clear();
  });
  $("labels").addEventListener("click",()=>{
    labels=!labels;$("labels").setAttribute("aria-pressed",String(labels));
    cy.edges().toggleClass("show-label",labels);
    if(selected) cy.getElementById(selected).connectedEdges().addClass("show-label");
  });
  cy.on("tap","node",event=>{
    const id=event.target.id(),now=performance.now();
    if(lastTap.id===id&&now-lastTap.time<320&&children(id).length){lastTap={id:null,time:0};drill(id);}
    else{lastTap={id,time:now};chooseNode(id);}
  });
  cy.on("tap","edge",event=>chooseEdge(event.target));
  cy.on("tap",event=>{if(event.target===cy){selected=null;clearHighlight();renderDefault();}});
  if(window.ResizeObserver) new ResizeObserver(()=>cy.resize()).observe($("graph"));
  render();
})();
