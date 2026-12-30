import csv
import hashlib
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch
import check_public as gate

class PublicGateTests(unittest.TestCase):
    def setUp(self):
        self.tmp = TemporaryDirectory()
        self.root = Path(self.tmp.name).resolve()
        self.files = {
            "BOM.csv": "id,item,quantity,planning_usd,notes\n01,part,1,12.34,planning\nTOTAL,,,12.34,\n",
            "README.md": "[BOM](BOM.csv)\n",
            "docs/tx01-v014-styles.jpg": b"mock v0.14 visualization bytes",
            "TX-01-concept.jpg": b"mock image bytes",
            "TX-01-public-design.pdf": b"mock archival document",
        }
        for name, body in self.files.items():
            p = self.root / name
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_bytes(body if isinstance(body,bytes) else body.encode())
        self.paths = set(self.files) | {gate.MANIFEST}
        self.manifest(self.paths)
        self.binary = {path: hashlib.sha256((self.root/path).read_bytes()).hexdigest() for path in gate.BINARY}
        self.patch = patch.object(gate,"BINARY",self.binary)
        self.patch.start()

    def tearDown(self):
        self.patch.stop()
        self.tmp.cleanup()

    def manifest(self, paths):
        p = self.root / gate.MANIFEST
        p.parent.mkdir(exist_ok=True)
        p.write_text(json.dumps({"schema":1, "paths":sorted(paths)}))

    def validate(self, paths=None):
        return gate.validate(self.root, paths=self.paths if paths is None else paths, verify_tag=False)

    def test_baseline(self):
        self.assertEqual(self.validate()["bom_planning_usd"],"12.34")

    def test_extra_file(self):
        with self.assertRaisesRegex(ValueError,"allowlist mismatch"):
            self.validate(self.paths | {"private.tar.gz"})

    def test_missing_file(self):
        with self.assertRaisesRegex(ValueError,"allowlist mismatch"):
            self.validate(self.paths - {"README.md"})

    def test_binary_tamper(self):
        (self.root/"TX-01-concept.jpg").write_bytes(b"tampered")
        with self.assertRaisesRegex(ValueError,"artifact changed"):
            self.validate()

    def test_new_visualization_tamper(self):
        (self.root/"docs/tx01-v014-styles.jpg").write_bytes(b"tampered")
        with self.assertRaisesRegex(ValueError,"artifact changed"):
            self.validate()

    def test_wrong_total(self):
        p=self.root/"BOM.csv"
        p.write_text(p.read_text().replace("TOTAL,,,12.34","TOTAL,,,12.35"))
        with self.assertRaisesRegex(ValueError,"arithmetic mismatch"):
            self.validate()

    def test_nonfinite_cost(self):
        p=self.root/"BOM.csv"
        p.write_text(p.read_text().replace("12.34,planning","NaN,planning"))
        with self.assertRaisesRegex(ValueError,"invalid cost"):
            self.validate()

    def test_link_missing(self):
        (self.root/"README.md").write_text("[broken](missing.md)")
        with self.assertRaisesRegex(ValueError,"unresolved repository link"):
            self.validate()

    def test_link_escape(self):
        (self.root/"README.md").write_text("[escape](../some.md)")
        with self.assertRaisesRegex(ValueError,"unresolved repository link"):
            self.validate()

    def test_secret_marker(self):
        (self.root/"README.md").write_text("-----BEGIN " + "PRIVATE KEY-----")
        with self.assertRaisesRegex(ValueError,"potential credential"):
            self.validate()

    def test_symlink(self):
        p=self.root/"README.md"
        p.unlink()
        p.symlink_to(self.root/"BOM.csv")
        with self.assertRaisesRegex(ValueError,"nonregular path"):
            self.validate()

    def test_case_duplicate(self):
        self.manifest(self.paths | {"readme.md"})
        with self.assertRaisesRegex(ValueError,"duplicate allowlist"):
            self.validate()

    def test_tag_drift(self):
        with patch.object(gate,"git",return_value=b"0"*40+b"\n"):
            with self.assertRaisesRegex(ValueError,"tag changed"):
                gate.validate(self.root,paths=self.paths,verify_tag=True)

    def test_exact_tag(self):
        with patch.object(gate,"git",return_value=gate.V010.encode()+b"\n"):
            self.assertEqual(gate.validate(self.root,paths=self.paths,verify_tag=True)["status"],"PASS")

if __name__=="__main__":
    unittest.main()
