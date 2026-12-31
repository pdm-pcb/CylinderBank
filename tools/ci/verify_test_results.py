import sys
import xml.etree.ElementTree as ET
from pathlib import Path


def verify_test_results(path: Path) -> None:
    root = ET.parse(path).getroot()
    tests = list(root.iter("testcase"))

    if not tests:
        raise SystemExit("No test results found")

    skipped = [
        test.attrib["name"]
        for test in tests
        if test.find("skipped") is not None
           or test.get("status") == "notrun"
    ]

    failed = [
        test.attrib["name"]
        for test in tests
        if test.find("failure") is not None
           or test.find("error") is not None
           or test.get("status") == "fail"
    ]

    if skipped:
        print("Unexpectedly skipped tests:")
        for name in skipped:
            print(f"  {name}")

    if failed:
        print("Failed tests:")
        for name in failed:
            print(f"  {name}")

    if skipped or failed:
        raise SystemExit(1)

    print(f"Verified {len(tests)} test results")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("Usage: verify_test_results.py <junit-xml>")

    verify_test_results(Path(sys.argv[1]))