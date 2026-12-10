import unittest
from datetime import datetime, timezone
from pathlib import Path

from configs.ci_job_budget import report


class CIJobBudgetTests(unittest.TestCase):
    def run_record(self):
        return {"id": 1, "created_at": "2026-11-16T00:00:00Z"}

    def job(self):
        return {
            "name": "checks",
            "started_at": "2026-11-16T00:00:00Z",
            "steps": [
                {
                    "name": "Compile",
                    "status": "completed",
                    "conclusion": "success",
                    "started_at": "2026-11-16T00:00:10Z",
                    "completed_at": "2026-11-16T00:02:00Z",
                },
                {
                    "name": "Tests",
                    "status": "completed",
                    "conclusion": "failure",
                    "started_at": "2026-11-16T00:02:00Z",
                    "completed_at": "2026-11-16T00:05:01Z",
                },
            ],
        }

    def test_cold_cache_whole_run_over_budget_fails(self):
        text, failed = report(self.run_record(), self.job(), "", datetime(2026, 11, 16, 0, 5, 1, tzinfo=timezone.utc))
        self.assertTrue(failed)
        self.assertIn("cold build cache", text)
        self.assertIn("301.0s", text)
        self.assertIn("| Tests | failure | 181.0 |", text)

    def test_restored_prefix_is_warm_and_over_budget_fails(self):
        text, failed = report(
            self.run_record(),
            self.job(),
            "swiftpm-mac-tool-previous-sha",
            datetime(2026, 11, 16, 0, 5, 1, tzinfo=timezone.utc),
        )
        self.assertTrue(failed)
        self.assertIn("301.0s", text)
        self.assertIn("Compile | success | 110.0", text)

    def test_exact_budget_boundary_passes(self):
        _, failed = report(self.run_record(), self.job(), "key", datetime(2026, 11, 16, 0, 5, tzinfo=timezone.utc))
        self.assertFalse(failed)

    def test_queue_and_late_job_cannot_bypass_whole_run_budget(self):
        job = self.job()
        job["started_at"] = "2026-11-16T00:04:50Z"
        text, failed = report(self.run_record(), job, "", datetime(2026, 11, 16, 0, 5, 1, tzinfo=timezone.utc))
        self.assertTrue(failed)
        self.assertIn("11.0s job wall time", text)
        self.assertIn("301.0s since run creation", text)
        self.assertIn("post-job cleanup", text)

    def test_cold_cache_exact_boundary_still_passes_without_exemption(self):
        text, failed = report(self.run_record(), self.job(), "", datetime(2026, 11, 16, 0, 5, tzinfo=timezone.utc))
        self.assertFalse(failed)
        self.assertIn("no cold-cache exemption", text)

    def test_monorepo_ci_enforces_300s_budget(self):
        monorepo_root = Path(__file__).resolve().parents[4]
        text = (monorepo_root / ".github/workflows/ci.yml").read_text()
        self.assertIn("exceeded the 300-second push budget", text)
        self.assertIn(
            '"--scratch-path"', (Path(__file__).resolve().parents[2] / "configs/check_domain_boundaries.py").read_text()
        )
