"""Unit tests for model validation and deterministic rendering (standard library only)."""
import copy
import json
import unittest

import generate


class ArchitectureModelTests(unittest.TestCase):
    def setUp(self):
        self.model = json.loads((generate.DOCS / "model.json").read_text(encoding="utf-8"))

    def test_current_model_and_output(self):
        generate.validate(self.model)
        result = generate.render(self.model)
        self.assertEqual(result, generate.render(self.model))
        self.assertEqual(result, (generate.DOCS / "explorer.html").read_bytes())

    def test_duplicate_node(self):
        self.model["nodes"].append(copy.deepcopy(self.model["nodes"][0]))
        with self.assertRaisesRegex(ValueError, "Duplicate node"):
            generate.validate(self.model)

    def test_parent_cycle(self):
        node = self.model["nodes"][1]
        node["parent"] = node["id"]
        with self.assertRaisesRegex(ValueError, "Invalid parent chain"):
            generate.validate(self.model)

    def test_unknown_edge_endpoint(self):
        self.model["edges"][0]["target"] = "missing-component"
        with self.assertRaisesRegex(ValueError, "Invalid edge"):
            generate.validate(self.model)

    def test_implemented_edge_to_planned_node(self):
        edge = next(e for e in self.model["edges"] if e["source"] == "sandbox" and e["target"] == "render")
        edge["status"] = "implemented"
        with self.assertRaisesRegex(ValueError, "Implemented edge"):
            generate.validate(self.model)

    def test_missing_source(self):
        self.model["nodes"][0]["sources"].append("docs/not-a-real-source.md")
        with self.assertRaisesRegex(ValueError, "Missing source"):
            generate.validate(self.model)

    def test_path_escape(self):
        self.model["nodes"][0]["sources"].append("../outside")
        with self.assertRaisesRegex(ValueError, "Non-repository source"):
            generate.validate(self.model)

    def test_roadmap_drift(self):
        self.model["objectives"][0]["done"] = False
        with self.assertRaisesRegex(ValueError, "M2 roadmap differs"):
            generate.validate(self.model)

    def test_unknown_view_node(self):
        self.model["views"][0]["nodes"].append("missing-component")
        with self.assertRaisesRegex(ValueError, "Invalid view nodes"):
            generate.validate(self.model)

    def test_script_data_escaping(self):
        self.model["nodes"][0]["summary"] = "</script><script>alert(1)</script>"
        output = generate.render(self.model)
        self.assertNotIn(b"</script><script>alert(1)</script>", output)
        self.assertIn(b"\\u003c/script\\u003e", output)


if __name__ == "__main__":
    unittest.main()
