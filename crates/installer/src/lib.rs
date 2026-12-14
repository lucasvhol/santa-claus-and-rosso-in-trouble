//! Installation manifest model for reversible mod deployment.

use std::path::{Path, PathBuf};

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct InstallPlan {
    pub target_dir: PathBuf,
    pub dry_run: bool,
    pub mod_files: Vec<String>,
    pub existing_proxy_detected: bool,
}

pub fn build_install_plan(target_dir: &Path, dry_run: bool) -> InstallPlan {
    let existing_proxy_detected = target_dir.join("d3d9.dll").exists();
    InstallPlan {
        target_dir: target_dir.to_path_buf(),
        dry_run,
        mod_files: vec![
            "d3d9.dll".to_string(),
            "scit-enhanced.toml".to_string(),
            "scit-enhanced-manifest.txt".to_string(),
        ],
        existing_proxy_detected,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn test_install_plan_non_destructive() {
        let plan = build_install_plan(Path::new("nonexistent_dir_xyz"), true);
        assert!(plan.dry_run);
        assert!(!plan.existing_proxy_detected);
        assert!(plan.mod_files.contains(&"d3d9.dll".to_string()));
    }
}
