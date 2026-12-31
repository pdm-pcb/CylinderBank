// Optional regression checks for explorer interactions. Uses the vendored graph
// library in headless mode and a minimal DOM adapter; no npm dependencies.
"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const {test} = require("node:test");
const cytoscape = require("./vendor/cytoscape/cytoscape.min.js");
const html = fs.readFileSync(path.join(__dirname,"../../docs/architecture/explorer.html"),"utf8");
const modelText = html.match(/<script id="model" type="application\/json">([\s\S]*?)<\/script>/)[1];
const script = fs.readFileSync(path.join(__dirname,"explorer.js"),"utf8");

class Element {
  constructor(tag) {
    this.tagName = tag;
    this.children = [];
    this.listeners = {};
    this.dataset = {};
    this.className = "";
    this._text = "";
    this.classList = {
      toggle:(name, enabled) => {
        const values = new Set(this.className.split(" ").filter(Boolean));
        if (enabled) values.add(name); else values.delete(name);
        this.className = [...values].join(" ");
      },
      add:name => this.classList.toggle(name,true),
      remove:name => this.classList.toggle(name,false)
    };
  }
  set textContent(value) { this._text=String(value);this.children=[]; }
  get textContent() { return this._text+this.children.map(c=>typeof c==="string"?c:c.textContent).join(""); }
  append(...args) { this.children.push(...args); }
  replaceChildren(...args) { this._text="";this.children=args; }
  addEventListener(name,handler) { this.listeners[name]=handler; }
  setAttribute(name,value) { this[name]=value; }
  emit(name) { this.listeners[name]?.({}); }
  click() { this.emit("click"); }
  querySelector(selector) {
    if (selector==='option[value="focus"]') return this.children.find(c=>c.value==="focus");
    return this.children.find(c=>c.tagName===selector);
  }
}

function explorer(t) {
  const ids = [...html.matchAll(/\bid="([a-z-]+)"/g)].map(m=>m[1]);
  const elements = Object.fromEntries(ids.map(id=>[id,new Element("div")]));
  elements.model.textContent = modelText;
  elements["remember-layout"].checked=true;
  elements["layout-select"].append(Object.assign(new Element("option"),{value:"focus"}));
  const filters = ["implemented","planned","exploratory"].map(value=>Object.assign(new Element("input"),{value,checked:true}));
  const document = {
    getElementById:id=>elements[id],
    createElement:tag=>new Element(tag),
    createTextNode:text=>String(text),
    querySelectorAll:selector=>({
      "#filters input":filters,
      "#views button":elements.views.children,
      "#component-list button":elements["component-list"].children.filter(c=>c.tagName==="button")
    })[selector]||[],
    querySelector:selector=>filters.find(f=>selector.includes('"'+f.value+'"'))
  };
  let cy;
  // Run in the same JS realm as Cytoscape: it checks for plain objects.
  new Function("document","window","performance","cytoscape",script)(
    document,{},performance,options=>{
      const {container,...rest}=options;
      cy=cytoscape({...rest,headless:true,styleEnabled:true});
      return cy;
    });
  t.after(()=>cy.destroy());
  const click=id=>elements[id].click();
  const view=name=>elements.views.children.find(b=>b.textContent===name).click();
  const layout=value=>{elements["layout-select"].value=value;elements["layout-select"].emit("change");};
  const filter=(status,checked)=>{
    const f=filters.find(f=>f.value===status);f.checked=checked;f.emit("change");
  };
  const remember=checked=>{
    elements["remember-layout"].checked=checked;elements["remember-layout"].emit("change");
  };
  const select=id=>elements["component-list"].children.find(b=>b.dataset.node===id).click();
  const action=name=>{
    const find=e=>e.tagName==="button"&&e.textContent===name?e:
      (e.children||[]).filter(c=>typeof c!=="string").map(find).find(Boolean);
    const b=find(elements.detail);assert.ok(b,name);b.click();
  };
  return {cy,elements,click,view,layout,filter,remember,select,action};
}
function positions(cy) {
  return cy.nodes().map(n=>({id:n.id(),...n.position()}));
}
function requireFinite(cy) {
  assert.ok(cy.nodes().nonempty());
  assert.ok(cy.nodes().every(n=>Number.isFinite(n.position("x"))&&Number.isFinite(n.position("y"))));
}
function requireSeparated(cy) {
  const ns=cy.nodes();
  for (let i=0;i<ns.length;i++) {
    for(let j=i+1;j<ns.length;j++) {
      const a=ns[i],b=ns[j];
      const horizontal=Math.abs(a.position("x")-b.position("x"));
      const vertical=Math.abs(a.position("y")-b.position("y"));
      assert.ok(horizontal>=(a.outerWidth()+b.outerWidth())/2 ||
        vertical>=(a.outerHeight()+b.outerHeight())/2,
        "Overlapping nodes: "+a.id()+" and "+b.id());
    }
  }
}

test("all views and layouts produce finite positions", t=>{
  const {cy,elements,view,layout}=explorer(t);
  const defaults={"Architecture":"force","Dependencies":"horizontal","Ownership":"vertical",
    "Execution":"horizontal","Data flow":"horizontal","M2 roadmap":"grouped","Deployment":"vertical"};
  for(const [name,algorithm] of Object.entries(defaults)) {
    view(name);assert.equal(elements["layout-select"].value,algorithm);requireFinite(cy);requireSeparated(cy);
  }
  view("Architecture");
  for(const algorithm of ["force","horizontal","vertical","grouped","radial","grid"]) {
    layout(algorithm);requireFinite(cy);requireSeparated(cy);
  }
});

test("navigation restores positions, viewport and algorithm", t=>{
  const {cy,elements,view,layout,click}=explorer(t);
  layout("radial");
  const node=cy.getElementById("vulkan");
  node.position({x:321,y:456});
  cy.viewport({zoom:0.8,pan:{x:42,y:-15}});
  const before=positions(cy), zoom=cy.zoom(), pan=cy.pan();
  view("Dependencies");click("back");
  assert.equal(elements["layout-select"].value,"radial");
  assert.deepEqual(positions(cy),before);
  assert.equal(cy.zoom(),zoom);assert.deepEqual(cy.pan(),pan);
  view("Deployment");view("Architecture");
  assert.deepEqual(positions(cy),before);
});

test("drill-down cache is independent of the overview", t=>{
  const {cy,elements,select,action,click}=explorer(t);
  const before=positions(cy);
  select("vulkan");action("Drill down");
  assert.equal(elements["view-title"].textContent,"Vulkan backend");
  cy.nodes()[0].position({x:654,y:987});
  const children=positions(cy);
  click("back");assert.deepEqual(positions(cy),before);
  select("vulkan");action("Drill down");
  assert.deepEqual(positions(cy),children);
});

test("filtered graphs are cached separately, including empty graphs", t=>{
  const {cy,filter,elements}=explorer(t);
  cy.getElementById("vulkan").position({x:1234,y:5678});
  const before=positions(cy);
  filter("planned",false);filter("exploratory",false);filter("implemented",false);
  assert.equal(cy.nodes().length,0);assert.equal(elements.fit.disabled,true);
  filter("implemented",true);filter("exploratory",true);filter("planned",true);
  assert.deepEqual(positions(cy),before);
  assert.equal(elements.fit.disabled,false);
});

test("fit preserves node positions; reset restores recommended layout", t=>{
  const {cy,layout,click,elements}=explorer(t);
  layout("grid");
  cy.nodes()[0].position({x:12345,y:-12345});
  const before=positions(cy);
  click("fit");assert.deepEqual(positions(cy),before);
  click("relayout");assert.notDeepEqual(positions(cy),before);
  click("reset-layout");assert.equal(elements["layout-select"].value,"force");requireFinite(cy);requireSeparated(cy);
});

test("disabling remember drops old positions, while retaining layout choice", t=>{
  const {cy,view,layout,remember,elements}=explorer(t);
  layout("grid");cy.getElementById("vulkan").position({x:3333,y:4444});
  const before=positions(cy);view("Ownership");view("Architecture");
  assert.deepEqual(positions(cy),before);
  remember(false);view("Ownership");view("Architecture");
  assert.notDeepEqual(positions(cy),before);assert.equal(elements["layout-select"].value,"grid");
  remember(true);const next=positions(cy);view("Ownership");view("Architecture");
  assert.deepEqual(positions(cy),next);
});

test("focused graph places incoming edges left and outgoing edges right", t=>{
  const {cy,view,select,action,elements,layout}=explorer(t);
  view("Dependencies");select("gpu-mesh");action("Focus connections");
  assert.equal(elements["layout-select"].value,"focus");
  const centre=cy.getElementById("gpu-mesh");
  assert.deepEqual({...centre.position()},{x:0,y:0});
  for(const n of centre.incomers("node")) {
    if(!centre.outgoers("node").contains(n)) assert.ok(n.position("x")<0);
  }
  for(const n of centre.outgoers("node")) {
    if(!centre.incomers("node").contains(n)) assert.ok(n.position("x")>0);
  }
  requireSeparated(cy);layout("radial");requireFinite(cy);requireSeparated(cy);
});

test("force-directed re-layout separates nodes with a new seed",t=>{
  const {cy,click}=explorer(t);
  for(let i=0;i<5;i++){click("relayout");requireFinite(cy);requireSeparated(cy);}
});

test("reset clears remembered positions for every filter of the current view",t=>{
  const {cy,filter,click,elements}=explorer(t);
  filter("planned",false);
  cy.getElementById("vulkan").position({x:-2345,y:6789});
  const custom=positions(cy);
  filter("planned",true);click("reset-layout");
  filter("planned",false);
  assert.notDeepEqual(positions(cy),custom);
  assert.equal(elements["layout-select"].value,"force");
});
