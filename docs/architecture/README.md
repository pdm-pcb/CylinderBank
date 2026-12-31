# Architecture Explorer

Open [explorer.html](explorer.html) directly in a browser (download the file first if viewing this on GitHub). The graph is a single offline HTML file with all styles, data, and JavaScript embedded. No server, npm, CDN, Python package installation, or network connection is required to browse it. Source and ADR links use GitHub and require connectivity.

Use the view selector, search field, status filters, pan/zoom, and component list to navigate. Select any component for its responsibilities, invariants, sources, tests, ADRs, children and relationships. Drill down into groups or focus a component's immediate connections. The M2 roadmap view includes every objective from ROADMAP.md.

## Graph layout

Each view starts with a layout suited to its purpose: force-directed for the architecture and drill-downs, hierarchical for ownership and deployment, left-to-right for dependencies, execution and data flow, grouped for the roadmap, and incoming/outgoing columns for focused connections. The toolbar also offers radial and grid layouts. The automatic layouts are heuristics, not guarantees of minimum edge crossings; drag individual nodes to refine them.

- **Layout:** choose another algorithm for the current view.
- **Re-layout:** run that algorithm again. Force-directed re-layout uses a new seed.
- **Fit:** fit the viewport to the current graph without changing node positions.
- **Reset:** discard the current view's remembered positions (including its filtered variants) and return to its recommended algorithm.
- **Remember manual positions:** enabled by default; preserves node positions, zoom and pan when navigating. Each view, drill-down and focus graph has its own layout, and each status-filter combination has its own remembered arrangement. Turning this off clears remembered coordinates and viewport state; your selected algorithm remains available.

Preferences live in memory for the open explorer tab. Reloading or closing the file clears them. No browser storage or network access is needed.

## Model semantics

- **Implemented:** present in the pinned source revision; not necessarily used by the live sandbox (e.g. indexed meshes and depth).
- **Planned:** scheduled work or a proposed M2 integration relationship. Names and placement of future components are illustrative, not prescribed C++ types or targets.
- **Exploratory:** possible future system, not a roadmap commitment.

Status applies separately to nodes and edges. Parentage is a documentation grouping, not C++ ownership. Arrows point from source to target: depends on, owns, outlives, calls, passes data to, builds, verifies, or deploys to. Ownership and lifetime relationships are deliberately distinct. Dependencies are curated architectural relationships, not an exhaustive include/call graph. Each view is a selected subset, not a claim that other relationships do not exist.

## Maintenance

The authoritative explorer input is [model.json](model.json); project decisions still live in ARCHITECTURE.md, ROADMAP.md and the ADRs. Update the model as implementation and decisions change. Update its snapshot SHA to the commit containing the source reviewed; links point to that revision, not to a developer's working tree. Add actual repository evidence and tests when marking a component implemented. Keep objective titles/check states aligned with the M2 checklist. Add narrow views rather than trying to visualize every source file.

From the repository root, using Python 3.10+:

```sh
python3 tools/architecture/generate.py
python3 tools/architecture/generate.py --check
python3 -m unittest discover -s tools/architecture -p 'test_*.py'
```

Optional graph interaction tests use Node.js 18+ with the already vendored Cytoscape library in headless mode (no npm packages or browser required):

```sh
node --test tools/architecture/test_explorer.cjs
```

Commit the model and regenerated explorer together. The generator validates identifiers, references, hierarchy, roadmap synchronization, source paths, vendor integrity and output freshness. Source evidence must exist in the working tree; the generator does not independently audit the pinned revision or infer architecture. No CMake or CI dependencies are added. An optional future CI job can run the two checks if the project wants to enforce freshness.

## Graph library

Cytoscape.js v3.35.1, MIT, is vendored under tools/architecture/vendor/cytoscape. See its accompanying LICENSE and README. The generator embeds the unmodified JavaScript distribution, verifies its SHA-256 and produces a deterministic HTML file.
