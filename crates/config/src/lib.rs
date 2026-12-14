//! Offline std-only configuration validator for scit-enhanced.toml.

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ConfigSummary {
    pub schema_version: i32,
    pub enabled: bool,
    pub window_mode: String,
    pub fps_limit: i32,
    pub warnings: Vec<String>,
}

pub fn validate_toml_text(input: &str) -> ConfigSummary {
    let mut summary = ConfigSummary {
        schema_version: 1,
        enabled: true,
        window_mode: "vanilla".to_string(),
        fps_limit: 0,
        warnings: Vec::new(),
    };
    let mut section = String::new();
    for (idx, raw_line) in input.lines().enumerate() {
        let line = raw_line.split('#').next().unwrap_or("").trim();
        if line.is_empty() {
            continue;
        }
        if line.starts_with('[') && line.ends_with(']') {
            section = line[1..line.len() - 1].trim().to_string();
            continue;
        }
        let Some((k, v)) = line.split_once('=') else {
            summary.warnings.push(format!("Malformed line {}", idx + 1));
            continue;
        };
        let key = k.trim();
        let val = v.trim().trim_matches('"');
        match (section.as_str(), key) {
            ("General", "schema_version") => {
                if let Ok(n) = val.parse::<i32>() {
                    summary.schema_version = n;
                }
            }
            ("General", "enabled") => summary.enabled = val == "true",
            ("Display", "window_mode") => summary.window_mode = val.to_string(),
            ("Performance", "fps_limit") => {
                if let Ok(n) = val.parse::<i32>() {
                    summary.fps_limit = if n == 0 { 0 } else { n.clamp(30, 150) };
                }
            }
            _ => {}
        }
    }
    summary
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn test_validate_defaults_and_clamping() {
        let s = validate_toml_text("[Display]\nwindow_mode = \"borderless\"\n[Performance]\nfps_limit = 240\n");
        assert_eq!(s.window_mode, "borderless");
        assert_eq!(s.fps_limit, 150);
    }
}
