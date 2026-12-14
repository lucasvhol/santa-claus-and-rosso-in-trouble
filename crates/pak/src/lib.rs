//! Offline std-only PKBE v1 archive parser and validator.

use std::collections::HashSet;
use std::fmt;

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct PkbeEntry {
    pub directory: String,
    pub filename: String,
    pub size: u64,
    pub offset: u64,
    pub crc32: u32,
    pub flags: u32,
}

#[derive(Debug, Clone)]
pub struct PkbeArchive {
    pub version: u32,
    pub data_offset: u64,
    pub dir_count: u32,
    pub entries: Vec<PkbeEntry>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct PkbeError(pub String);

impl fmt::Display for PkbeError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        write!(f, "{}", self.0)
    }
}

impl std::error::Error for PkbeError {}

fn read_u32_be(buf: &[u8], pos: usize) -> Result<u32, PkbeError> {
    let slice = buf
        .get(pos..pos + 4)
        .ok_or_else(|| PkbeError(format!("unexpected EOF reading u32 at {pos}")))?;
    Ok(u32::from_be_bytes([slice[0], slice[1], slice[2], slice[3]]))
}

fn read_u64_be(buf: &[u8], pos: usize) -> Result<u64, PkbeError> {
    let slice = buf
        .get(pos..pos + 8)
        .ok_or_else(|| PkbeError(format!("unexpected EOF reading u64 at {pos}")))?;
    Ok(u64::from_be_bytes([
        slice[0], slice[1], slice[2], slice[3], slice[4], slice[5], slice[6], slice[7],
    ]))
}

pub fn parse_pkbe_bytes(data: &[u8]) -> Result<PkbeArchive, PkbeError> {
    if data.len() < 24 {
        return Err(PkbeError("file smaller than 24-byte PKBE header".into()));
    }
    if &data[0..4] != b"PKBE" {
        return Err(PkbeError("invalid PKBE magic".into()));
    }
    let version = read_u32_be(data, 4)?;
    if version != 1 {
        return Err(PkbeError(format!("unsupported PKBE version {version}")));
    }
    let data_offset = read_u64_be(data, 8)?;
    let dir_count = read_u32_be(data, 16)?;
    if data_offset < 24 || data_offset as usize > data.len() {
        return Err(PkbeError("invalid data_offset".into()));
    }

    let toc = &data[24..data_offset as usize];
    let mut pos = 0usize;
    let mut entries = Vec::new();
    let mut seen = HashSet::new();

    for _ in 0..dir_count {
        let _dir_id = read_u32_be(toc, pos)?;
        let dir_name_len = read_u32_be(toc, pos + 4)? as usize;
        let file_count = read_u32_be(toc, pos + 8)?;
        let _dir_unk = read_u32_be(toc, pos + 12)?;
        pos += 16;

        let dir_bytes = toc
            .get(pos..pos + dir_name_len)
            .ok_or_else(|| PkbeError("truncated dir_name".into()))?;
        let dir_name = std::str::from_utf8(dir_bytes.split(|&b| b == 0).next().unwrap_or(b""))
            .map_err(|_| PkbeError("invalid UTF-8 dir_name".into()))?
            .to_string();
        pos += dir_name_len;

        for _ in 0..file_count {
            let fname_len = read_u32_be(toc, pos)? as usize;
            let size = read_u64_be(toc, pos + 4)?;
            let offset = read_u64_be(toc, pos + 12)?;
            let crc32 = read_u32_be(toc, pos + 20)?;
            let flags = read_u32_be(toc, pos + 24)?;
            pos += 28;

            let fname_bytes = toc
                .get(pos..pos + fname_len)
                .ok_or_else(|| PkbeError("truncated filename".into()))?;
            let filename = std::str::from_utf8(fname_bytes.split(|&b| b == 0).next().unwrap_or(b""))
                .map_err(|_| PkbeError("invalid UTF-8 filename".into()))?
                .to_string();
            pos += fname_len;

            if offset < data_offset || offset.saturating_add(size) > data.len() as u64 {
                return Err(PkbeError(format!("out-of-bounds entry {dir_name}{filename}")));
            }
            if dir_name.contains("..") || filename.contains("..") {
                return Err(PkbeError("path traversal detected".into()));
            }
            let norm = format!("{dir_name}{filename}").to_lowercase();
            if !seen.insert(norm.clone()) {
                return Err(PkbeError(format!("duplicate entry {norm}")));
            }

            entries.push(PkbeEntry {
                directory: dir_name.clone(),
                filename,
                size,
                offset,
                crc32,
                flags,
            });
        }
    }

    Ok(PkbeArchive {
        version,
        data_offset,
        dir_count,
        entries,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn test_parse_synthetic_pkbe() {
        let dir_name = b"\\bin_win32\\test\\\0";
        let file_name = b"hello.txt\0";
        let payload = b"HELLO";
        let data_offset = (24 + 16 + dir_name.len() + 28 + file_name.len()) as u64;

        let mut blob = Vec::new();
        blob.extend_from_slice(b"PKBE");
        blob.extend_from_slice(&1u32.to_be_bytes());
        blob.extend_from_slice(&data_offset.to_be_bytes());
        blob.extend_from_slice(&1u32.to_be_bytes());
        blob.extend_from_slice(&0u32.to_be_bytes());

        blob.extend_from_slice(&1u32.to_be_bytes());
        blob.extend_from_slice(&(dir_name.len() as u32).to_be_bytes());
        blob.extend_from_slice(&1u32.to_be_bytes());
        blob.extend_from_slice(&0u32.to_be_bytes());
        blob.extend_from_slice(dir_name);

        blob.extend_from_slice(&(file_name.len() as u32).to_be_bytes());
        blob.extend_from_slice(&(payload.len() as u64).to_be_bytes());
        blob.extend_from_slice(&data_offset.to_be_bytes());
        blob.extend_from_slice(&0x12345678u32.to_be_bytes());
        blob.extend_from_slice(&0u32.to_be_bytes());
        blob.extend_from_slice(file_name);
        blob.extend_from_slice(payload);

        let arc = parse_pkbe_bytes(&blob).expect("valid pkbe");
        assert_eq!(arc.entries.len(), 1);
        assert_eq!(arc.entries[0].filename, "hello.txt");
        assert_eq!(arc.entries[0].size, 5);
    }

    #[test]
    fn test_reject_malformed_magic() {
        let err = parse_pkbe_bytes(&[0u8; 32]).unwrap_err();
        assert!(err.0.contains("magic"));
    }
}
