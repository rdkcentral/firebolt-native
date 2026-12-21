/**
 * Convert OpenSpec spec.md files to VitePress Markdown documentation
 *
 * This script reads Firebolt API spec files from openspec/specs/api/<module>/spec.md
 * and generates VitePress-compatible Markdown files in docs/api/<module>.md
 *
 * Spec format assumptions:
 * - YAML frontmatter with module metadata (module, version, platform, stability, description)
 * - Types array with name, description, and properties
 * - Properties array with name, description, result, and examples
 * - Actions array with name, description, params, and result
 * - Events array with name, description, params
 * - Description fields may contain multiline text
 * - Examples contain description and result fields
 *
 * Usage:
 *   node scripts/convert-specs-to-docs.cjs
 *
 * Output:
 *   docs/api/<module>.md for each module (excludes 'shared' module)
 */

const fs = require('node:fs');
const path = require('node:path');
const yaml = require('js-yaml');

const root = path.resolve(__dirname, '..');
const specsDir = path.join(root, 'openspec/specs/api');
const outputDir = path.join(root, 'docs/api');

// Function to recursively find all spec.md files
function findSpecFiles(dir, results = []) {
  const entries = fs.readdirSync(dir, { withFileTypes: true });
  
  for (const entry of entries) {
    const fullPath = path.join(dir, entry.name);
    
    if (entry.isDirectory()) {
      findSpecFiles(fullPath, results);
    } else if (entry.name === 'spec.md') {
      results.push(fullPath);
    }
  }
  
  return results;
}

// Get all spec.md files recursively
const allSpecFiles = findSpecFiles(specsDir);

// Filter specs based on platform
const specFiles = allSpecFiles.filter(specFile => {
  const content = fs.readFileSync(specFile, 'utf8');
  const frontmatterMatch = content.match(/^---\n([\s\S]*?)\n---/);
  if (frontmatterMatch) {
    const frontmatter = yaml.load(frontmatterMatch[1]);
    // Exclude web-only modules (only include native and both)
    return frontmatter.platform !== 'web';
  }
  return true;
});



console.log(`Found ${specFiles.length} spec files:`);
specFiles.forEach(file => console.log(`  - ${file}`));

// Process each spec file
specFiles.forEach(specFile => {
  const content = fs.readFileSync(specFile, 'utf8');

  // Split frontmatter and content
  const frontmatterMatch = content.match(/^---\n([\s\S]*?)\n---\n([\s\S]*)$/);
  if (!frontmatterMatch) {
    throw new Error(`No frontmatter found in ${specFile}`);
  }

  const frontmatterText = frontmatterMatch[1];
  const markdownContent = frontmatterMatch[2];

  // Parse YAML frontmatter
  let frontmatter;
  try {
    // Use default schema to parse quoted references correctly
    frontmatter = yaml.load(frontmatterText);
  } catch (e) {
    throw new Error(`Failed to parse YAML in ${specFile}: ${e.message}`);
  }

  const moduleName = frontmatter.module;
  if (!moduleName) {
    throw new Error(`No module name in ${specFile}`);
  }

  console.log(`Processing module: ${moduleName}`);

  // The Crypto module is served by the firebolt::crypto client library
  // (CryptoClient + IFireboltCrypto operation objects), not the
  // FireboltResult<T> pattern used by core/extension modules.
  const isCryptoModule = moduleName === 'Crypto';
  const cryptoCalls = {
    loadKey:              { params: 'req',             thenArg: 'const firebolt::crypto::LoadKeyResult& result',             result: 'firebolt::crypto::LoadKeyResult' },
    keyExists:            { params: 'req',             thenArg: 'const firebolt::crypto::KeyExistsResult& result',           result: 'firebolt::crypto::KeyExistsResult' },
    unloadKey:            { params: 'keyId',           thenArg: '',                                                          result: null },
    flushKeys:            { params: '',                thenArg: '',                                                          result: null },
    generateKeyPair:      { params: 'req',             thenArg: 'const firebolt::crypto::GenerateKeyPairResult& result',     result: 'firebolt::crypto::GenerateKeyPairResult' },
    deriveSessionKeys:    { params: 'req',             thenArg: 'const firebolt::crypto::DeriveSessionKeysResult& result',   result: 'firebolt::crypto::DeriveSessionKeysResult' },
    generateKey:          { params: 'req',             thenArg: 'const firebolt::crypto::GenerateKeyResult& result',         result: 'firebolt::crypto::GenerateKeyResult' },
    getKeyInfo:           { params: 'keyId',           thenArg: 'const firebolt::crypto::GetKeyInfoResult& result',          result: 'firebolt::crypto::GetKeyInfoResult' },
    importKey:            { params: 'req',             thenArg: 'const firebolt::crypto::ImportKeyResult& result',           result: 'firebolt::crypto::ImportKeyResult' },
    exportKey:            { params: 'req',             thenArg: 'const firebolt::crypto::ExportKeyResult& result',           result: 'firebolt::crypto::ExportKeyResult' },
    generateRandom:       { params: 'numOfBytes',      thenArg: 'const firebolt::crypto::GenerateRandomResult& result',      result: 'firebolt::crypto::GenerateRandomResult' },
    sign:                 { params: 'req',             thenArg: 'const firebolt::crypto::SignResult& result',                result: 'firebolt::crypto::SignResult' },
    verify:               { params: 'req',             thenArg: 'bool valid',                                                result: 'bool' },
    encrypt:              { params: 'req',             thenArg: 'const firebolt::crypto::EncryptResult& result',             result: 'firebolt::crypto::EncryptResult' },
    decrypt:              { params: 'req',             thenArg: 'const firebolt::crypto::DecryptResult& result',             result: 'firebolt::crypto::DecryptResult' },
    allocateSharedBuffer: { params: 'requestedSize',   thenArg: 'const firebolt::crypto::AllocateSharedBufferResult& result', result: 'firebolt::crypto::AllocateSharedBufferResult' },
    releaseSharedBuffer:  { params: 'bufferId',        thenArg: '',                                                          result: null },
  };

  // Determine module type and path info
  const specPathParts = specFile.split(path.sep);
  const apiIndex = specPathParts.indexOf('api');
  const moduleType = specPathParts[apiIndex + 1]; // 'core' or 'extension'
  const modulePath = specPathParts[apiIndex + 2] || moduleName; // e.g., 'device' or 'nrdp'

  // Helper to convert module name to lowercase for C++ namespace
  const moduleNameLower = moduleName.toLowerCase();

  // Helper to convert action name to PascalCase for C++ methods
  // Matches Python's capitalize() which uppercases first char and lowercases the rest
  function toPascalCase(name) {
    return name.charAt(0).toUpperCase() + name.slice(1).toLowerCase();
  }

  // Helper to convert action name to preserve casing for type names
  // Matches header generator: uppercase the first character and preserve the rest
  function toTypeCase(name) {
    return name.charAt(0).toUpperCase() + name.slice(1);
  }

  // Helper to convert property name to Get{PascalCase} for C++ methods
  // Matches Python's capitalize() which uppercases first char and lowercases the rest
  function toPropertyMethod(name) {
    return 'Get' + name.charAt(0).toUpperCase() + name.slice(1).toLowerCase();
  }

  // Helper to convert event name to On{PascalCase} for C++ methods (strips "on" prefix)
  // Matches the header generator: uppercase the first character and preserve the rest
  function toEventMethod(name) {
    // Strip "on" prefix if present
    let eventName = name;
    if (eventName.startsWith('on') && eventName.length > 2) {
      eventName = eventName.slice(2);
    }
    return 'On' + eventName.charAt(0).toUpperCase() + eventName.slice(1);
  }

  // Helper to map result type (converts enums to std::string for results)
  // Mirrors Python's map_result_type() behavior
  function mapResultType(typeDef, moduleTypes = []) {
    if (!typeDef) return 'void';
    
    // Handle null/void type
    if (typeDef.type === 'null' || typeDef.type === 'void') return 'void';
    
    // Handle references
    let ref = typeDef.$ref;
    if (!ref && typeDef.type && typeof typeDef.type === 'object' && typeDef.type.$ref) {
      ref = typeDef.type.$ref;
    }
    
    if (ref) {
      // Handle local references like "#/types/SomeType"
      if (ref.startsWith('#/types/')) {
        const typeName = ref.replace('#/types/', '');
        // Check if this is an enum type - if so, return std::string
        const isEnum = moduleTypes.some(t => t.name === typeName && t.kind === 'enum');
        if (isEnum) return 'std::string';
        return sanitizeIdentifier(typeName);
      }
      // Handle shared references
      if (ref.startsWith('shared:')) {
        const typeName = ref.replace('shared:', '');
        // Check if this is an enum type - if so, return std::string
        const isEnum = moduleTypes.some(t => t.name === typeName && t.kind === 'enum');
        if (isEnum) return 'std::string';
        return sanitizeIdentifier(typeName);
      }
    }
    
    // For other types, fall back to regular type resolution
    return getCppType(typeDef);
  }

  // Helper to get return type variable name
  function getReturnVarName(type) {
    if (type === 'std::string' || type === 'string') return 'value';
    if (type === 'bool' || type === 'boolean') return 'value';
    if (type === 'double' || type === 'number') return 'value';
    if (type === 'uint64_t' || type === 'unsigned' || type === 'integer') return 'value';
    if (type.startsWith('std::vector')) return 'values';
    return 'returnValue';  // Use 'returnValue' instead of 'result' to avoid collision
  }

  // Generate VitePress frontmatter
  const description = frontmatter.description || '';
  // Sanitize description for YAML frontmatter: replace newlines, escape double quotes, replace em dashes, escape angle brackets, and truncate if too long
  const sanitizedDescription = description
    .replace(/\n/g, ' ')
    .replace(/"/g, '\\"')
    .replace(/[\u2014\u2013]/g, '--')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
    .substring(0, 500); // Truncate to avoid YAML parsing issues
  const vitepressFrontmatter = `---
title: "${moduleName}"
description: "${sanitizedDescription}"
---

`;

  // Collect inline types from action results, event payloads, and action params
  const inlineTypes = new Map();

  // Generate module content
  let markdown = vitepressFrontmatter;
  // Use markdown syntax instead of HTML div to avoid Vue parsing issues
  markdown += `# ${moduleName}\n\n`;
  // Sanitize body description: replace em dashes with regular dashes
  let bodyDescription = sanitizeText(frontmatter.description || '');
  // For Shared module, provide a web-focused description
  if (moduleName === 'Shared') {
    bodyDescription = 'Common type definitions used across Firebolt Web modules. This page documents types that are referenced by multiple modules.';
  }
  markdown += `${bodyDescription}\n\n`;

  // Add setup section
  markdown += `## Setup\n\n`;
  // Skip setup section for Shared module
  if (moduleName !== 'Shared') {
    // Determine module's max version
    const baseline = frontmatter.baseline || 'V1';
    const maxVersion = getModuleMaxVersion(frontmatter, baseline);
    const isVersioned = maxVersion > baseline;

    if (isCryptoModule) {
      markdown += `\`\`\`cpp\n#include "firebolt/crypto/CryptoClient.h"\n#include "firebolt/crypto/IFireboltCrypto.h"\n#include "firebolt/transport/SecureTransport.h"\n\n`;
      markdown += `// Any firebolt::IFireboltBufferTransport implementation works;\n`;
      markdown += `// SecureTransport talks to the secure gateway over UDS.\n`;
      markdown += `auto transport = std::make_shared<firebolt::transport::SecureTransport>();\n`;
      markdown += `transport->open();\n\n`;
      markdown += `auto client = std::make_shared<firebolt::crypto::CryptoClient>(transport);\n`;
      if (isVersioned) {
        markdown += `\`\`\`\n\n`;
        markdown += `### Version Selection\n\n`;
        markdown += `This module has multiple API versions. Choose the version that matches your needs:\n\n`;
        markdown += `#### V1 API (Baseline)\n`;
        markdown += `\`\`\`cpp\nauto crypto = client->getCryptoInterface${baseline}();\n\`\`\`\n\n`;
        markdown += `#### V2 API (Enhanced)\n`;
        markdown += `\`\`\`cpp\nauto cryptoV2 = client->getCryptoInterface${maxVersion}();\n\`\`\`\n\n`;
        markdown += `Use V2 if you need V2-specific features. V2 includes all V1 features via inheritance.\n\n`;
      } else {
        markdown += `auto crypto = client->getCryptoInterface${baseline}();\n\`\`\`\n\n`;
      }
    } else {
      // Don't link to core/index - the sidebar provides navigation
      markdown += `See the Core APIs documentation for CMake setup, transport initialization, and client instantiation.\n\n`;
      const headerPath = moduleType === 'extension' ? `extension/${moduleName}/${moduleNameLower}.h` : `core/${moduleName}.h`;
      markdown += `\`\`\`cpp\n#include "firebolt/${headerPath}"\n\n`;
      markdown += `using namespace firebolt::${moduleType === 'extension' ? 'extension' : 'core'}::${moduleNameLower};\nusing firebolt::common::FireboltResult;\n\n`;

      // For versioned modules, show version selection
      if (isVersioned) {
        markdown += `\`\`\`\n\n`;
        markdown += `### Version Selection\n\n`;
        markdown += `This module has multiple API versions. Choose the version that matches your needs:\n\n`;
        markdown += `#### V1 API (Baseline)\n`;
        markdown += `\`\`\`cpp\n`;
        markdown += `auto& ${moduleNameLower} = ${getHandleName(moduleName, baseline, baseline)}(client);\n`;
        markdown += `\`\`\`\n\n`;
        markdown += `#### V2 API (Enhanced)\n`;
        markdown += `\`\`\`cpp\n`;
        markdown += `auto& ${moduleNameLower}V2 = ${getHandleName(moduleName, maxVersion, baseline)}(client);\n`;
        markdown += `\`\`\`\n\n`;
        markdown += `Use V2 if you need V2-specific features. V2 includes all V1 features via inheritance.\n\n`;
      } else {
        // Single version - use baseline handle
        markdown += `auto& ${moduleNameLower} = ${getHandleName(moduleName, baseline, baseline)}(client);\n\`\`\`\n\n`;
      }
    }
  }

  // Add version and platform info (normalize version to 9.0)
  markdown += `**Version:** 9.0\n\n`;
  if (frontmatter.platform) {
    markdown += `**Platform:** ${frontmatter.platform}\n\n`;
  }
  if (frontmatter.stability) {
    markdown += `**Stability:** ${frontmatter.stability}\n\n`;
  }

  // Track what sections exist
  for (const section of ['properties', 'actions', 'events']) {
    frontmatter[section] = (frontmatter[section] || []).filter(item => item.platform !== 'web');
  }
  const hasProperties = frontmatter.properties.length > 0;
  const hasActions = frontmatter.actions.length > 0;
  const hasEvents = frontmatter.events.length > 0;
  const hasTypes = frontmatter.types && frontmatter.types.length > 0;

  // Determine if module has multiple versions
  const baseline = frontmatter.baseline || 'V1';
  const maxVersion = getModuleMaxVersion(frontmatter, baseline);
  const isVersioned = maxVersion > baseline;

  // Helper function to sanitize text for Vue/VitePress
  function sanitizeText(text) {
    if (!text) return '';
    // Replace em dash (U+2014) and en dash (U+2013) with regular dashes, and escape angle brackets
    return text
      .replace(/[\u2014\u2013]/g, '--')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;');
  }

  // Helper function to determine parameter pattern (matches inject-js generator logic)
  function getParamPattern(params, types) {
    if (!params || params.length === 0) {
      return 'no-params';
    }
    if (params.length === 1) {
      const param = params[0];
      // Check for single-primitive-wrap pattern:
      // - param is a NamedRef to an object type OR inline object
      // - object has exactly 1 property
      // - that property is required
      // - that property is a primitive type

      // First check for NamedRef pattern
      if (param.type && param.type.$ref) {
        const ref = param.type.$ref;
        if (typeof ref === 'string' && ref.includes('#/types/')) {
          const match = ref.match(/\/types\/(.+)$/);
          const typeName = match ? match[1] : ref;
          const typeDecl = types.find(t => t.name === typeName);
          if (typeDecl && typeDecl.kind === 'object' &&
              typeDecl.properties && typeDecl.properties.length === 1 &&
              typeDecl.properties[0].required &&
              typeDecl.properties[0].type && typeof typeDecl.properties[0].type === 'string') {
            // Check if it's a primitive type
            const primitiveTypes = ['string', 'number', 'bool', 'boolean', 'integer', 'unsigned'];
            if (primitiveTypes.includes(typeDecl.properties[0].type)) {
              return 'primitive-wrap';
            }
          }
        }
      }

      // Check for inline object pattern (like appInfo)
      if (param.type === 'object' && param.properties && param.properties.length === 1) {
        const prop = param.properties[0];
        if (prop.required && prop.type && typeof prop.type === 'string') {
          const primitiveTypes = ['string', 'number', 'bool', 'boolean', 'integer', 'unsigned'];
          if (primitiveTypes.includes(prop.type)) {
            return 'primitive-wrap';
          }
        }
      }
    }
    return 'single-param';
  }

  // Helper function to get C++ type without markdown links (for code examples)
  // This mirrors the Python header generator's map_type function
  function getCppType(result, propertyName = null) {
    if (!result) return 'void';
    
    // Type mapping from spec types to C++ types (matches Python TYPE_MAP)
    const TYPE_MAP = {
      'bool': 'bool',
      'boolean': 'bool',
      'string': 'std::string',
      'integer': 'uint64_t',
      'unsigned': 'uint64_t',
      'double': 'double',
      'number': 'double',
    };
    
    if (typeof result === 'string') {
      // Remove any markdown links
      const type = result.replace(/\[.*?\]\(.*?\)/g, (match, type) => {
        // Extract just the type name from [Type](#link) or [Type](/path#link)
        const match2 = match.match(/\[(.*?)\]/);
        return match2 ? match2[1] : match;
      });
      
      // Handle "#/types/SomeType" format
      if (type.includes('#/types/')) {
        const match = type.match(/\/types\/(.+)$/);
        const typeName = match ? match[1] : type;
        return sanitizeIdentifier(typeName);
      }
      
      // Handle "shared:SomeType" format
      if (type.includes('shared:')) {
        const typeName = type.replace('shared:', '');
        return `shared::${sanitizeIdentifier(typeName)}`;
      }
      
      // Special case: agePolicy property should use AgePolicy type
      if (propertyName === 'agePolicy' && type === 'string') {
        return 'shared::AgePolicy';
      }
      
      // Map primitive types
      if (TYPE_MAP[type]) {
        return TYPE_MAP[type];
      }
      
      // Map "object" to "FireboltObject" for C++ code
      if (type === 'object') {
        return 'FireboltObject';
      }
      
      return type;
    }
    
    if (typeof result === 'object') {
      const typeValue = result.type;
      const itemsValue = result.items;
      const refValue = result.$ref;
      const propName = result.name || propertyName;
      
      // Handle $ref (like Accessibility pattern): { $ref: "#/types/TypeName" }
      if (refValue) {
        const ref = refValue;
        if (typeof ref === 'string') {
          if (ref.includes('shared:')) {
            const typeName = ref.replace('shared:', '');
            return `shared::${sanitizeIdentifier(typeName)}`;
          }
          const match = ref.match(/\/types\/(.+)$/);
          const typeName = match ? match[1] : ref;
          return sanitizeIdentifier(typeName);
        }
        // If it's a YAML reference, try to convert to string
        try {
          const refStr = String(ref);
          if (refStr.includes('shared:')) {
            const typeName = refStr.replace('shared:', '');
            return `shared::${sanitizeIdentifier(typeName)}`;
          }
          const match = refStr.match(/\/types\/(.+)$/);
          const typeName = match ? match[1] : refStr;
          return sanitizeIdentifier(typeName);
        } catch {
          return 'FireboltObject';
        }
      }
      
      // Special case: agePolicy property should use AgePolicy type
      if (propName === 'agePolicy' && typeValue === 'string') {
        return 'shared::AgePolicy';
      }
      
      if (typeValue) {
        if (typeof typeValue === 'string') {
          // Map primitive types
          if (TYPE_MAP[typeValue]) {
            const baseType = TYPE_MAP[typeValue];
            if (itemsValue) {
              const itemsType = getCppType(itemsValue);
              return `std::vector<${itemsType}>`;
            }
            return baseType;
          }
          
          // Handle array type
          if (typeValue === 'array') {
            if (itemsValue) {
              const itemsType = getCppType(itemsValue);
              return `std::vector<${itemsType}>`;
            }
            return 'std::vector<std::string>';
          }
          
          // Map "object" to "FireboltObject" for C++ code
          if (typeValue === 'object') {
            if (itemsValue) {
              const itemsType = getCppType(itemsValue);
              return `std::vector<${itemsType}>`;
            }
            return 'FireboltObject';
          }
          
          if (itemsValue) {
            const itemsType = getCppType(itemsValue);
            return `std::vector<${itemsType}>`;
          }
          
          return typeValue;
        }
        
        if (typeof typeValue === 'object') {
          // Handle nested { $ref: "..." }
          if (typeValue.$ref) {
            const ref = typeValue.$ref;
            if (typeof ref === 'string') {
              if (ref.includes('shared:')) {
                const typeName = ref.replace('shared:', '');
                return `shared::${sanitizeIdentifier(typeName)}`;
              }
              const match = ref.match(/\/types\/(.+)$/);
              const typeName = match ? match[1] : ref;
              return sanitizeIdentifier(typeName);
            }
            // Handle case where $ref is still an object due to YAML parsing
            if (ref && typeof ref === 'object' && ref.$ref) {
              const refStr = ref.$ref;
              if (refStr.includes('shared:')) {
                const typeName = refStr.replace('shared:', '');
                return `shared::${sanitizeIdentifier(typeName)}`;
              }
              const match = refStr.match(/\/types\/(.+)$/);
              const typeName = match ? match[1] : refStr;
              return sanitizeIdentifier(typeName);
            }
          }
          
          // Handle nested { type: "bool", items: "string" } for arrays
          if (typeValue.type) {
            const baseType = typeValue.type;
            const items = typeValue.items;
            
            // Map primitive types
            if (TYPE_MAP[baseType]) {
              if (items) {
                const itemsType = getCppType(items);
                return `std::vector<${itemsType}>`;
              }
              return TYPE_MAP[baseType];
            }
            
            if (baseType === 'array') {
              if (items) {
                const itemsType = getCppType(items);
                return `std::vector<${itemsType}>`;
              }
              return 'std::vector<std::string>';
            }
            
            if (items) {
              const itemsType = getCppType(items);
              return `std::vector<${itemsType}>`;
            }
            
            // Map "object" to "FireboltObject" for C++ code
            if (baseType === 'object') {
              return 'FireboltObject';
            }
            
            return baseType;
          }
        }
        
        return typeValue;
      }
      
      // For complex objects, return FireboltObject
      return 'FireboltObject';
    }
    
    return typeof result;
  }
  
  // Helper to sanitize identifier (matches Python sanitize_identifier)
  function sanitizeIdentifier(wireValue) {
    // Convert to string if it's not already
    wireValue = String(wireValue);
    
    // Replace non-alphanumeric characters with underscores
    let safe = "";
    for (let i = 0; i < wireValue.length; i++) {
      const c = wireValue[i];
      if (c.match(/[a-zA-Z0-9]/)) {
        safe += i === 0 ? c.toUpperCase() : c;
      } else {
        safe += "_";
      }
    }
    // Prefix with underscore if starts with digit
    if (safe && safe[0].match(/[0-9]/)) {
      safe = "_" + safe;
    }
    return safe;
  }
  
  // Helper to strip "on" prefix from event names (matches Python strip_event_prefix)
  function stripEventPrefix(eventName) {
    if (eventName.startsWith('on') && eventName.length > 2) {
      return eventName.slice(2);
    }
    return eventName;
  }
  
  // Helper to get result model name from action name (matches Python get_result_model_name)
  function getResultModelName(actionName) {
    return sanitizeIdentifier(actionName) + "Result";
  }
  
  // Helper to get payload model name from event name (matches Python get_payload_model_name)
  function getPayloadModelName(eventName) {
    return sanitizeIdentifier(stripEventPrefix(eventName)) + "Payload";
  }

  // Helper to parse version tag from an item (action, parameter, or type)
  // Mirrors Python's parse_version_tag() function
  function parseVersionTag(item, baseline = 'V1') {
    if (!item) return baseline;
    return item.version || baseline;
  }

  // Helper to determine action version by checking its own version tag
  // and the max version of its parameters
  // Mirrors Python's get_action_version() function
  function getActionVersion(action, baseline = 'V1') {
    if (action.version) return action.version;
    
    const params = action.params || [];
    let maxVersion = baseline;
    
    for (const param of params) {
      const paramVersion = parseVersionTag(param, baseline);
      if (paramVersion > maxVersion) {
        maxVersion = paramVersion;
      }
    }
    
    return maxVersion;
  }

  // Helper to get versioned type name (e.g., WatchedParams -> WatchedParamsV2)
  // Mirrors Python's get_versioned_type_name() function
  function getVersionedTypeName(baseName, version, baseline = 'V1') {
    if (version === baseline) return baseName;
    return `${baseName}${version}`;
  }

  // Helper to determine module's max version by checking all actions, parameters, and types
  function getModuleMaxVersion(frontmatter, baseline = 'V1') {
    let maxVersion = baseline;
    
    // Check actions
    for (const action of frontmatter.actions || []) {
      const actionVersion = getActionVersion(action, baseline);
      if (actionVersion > maxVersion) {
        maxVersion = actionVersion;
      }
    }
    
    // Check types
    for (const type of frontmatter.types || []) {
      const typeVersion = parseVersionTag(type, baseline);
      if (typeVersion > maxVersion) {
        maxVersion = typeVersion;
      }
    }
    
    return maxVersion;
  }

  // Helper to get handle function name for a specific version
  function getHandleName(moduleName, version, baseline = 'V1') {
    if (version === baseline) {
      return `Get${moduleName}Handle`;
    }
    return `Get${moduleName}${version}Handle`;
  }

  // Helper to filter items by version
  function filterByVersion(items, targetVersion, baseline = 'V1') {
    if (!items) return [];
    // For baseline, include items with no version tag or version == baseline
    // For higher versions, include items with version == targetVersion
    return items.filter(item => {
      const itemVersion = parseVersionTag(item, baseline);
      if (targetVersion === baseline) {
        return itemVersion === baseline;
      }
      return itemVersion === targetVersion;
    });
  }

  // Helper to check if an item has a specific version
  function hasVersion(item, targetVersion, baseline = 'V1') {
    if (!item) return false;
    const itemVersion = parseVersionTag(item, baseline);
    return itemVersion === targetVersion;
  }

  // Helper function to format return type (for display - keeps markdown links)
  function formatReturnType(result, propertyName = null, actionName = null) {
    if (!result) return 'void';
    if (typeof result === 'string') {
      // Handle "#/types/SomeType" format
      if (result.includes('#/types/')) {
        const match = result.match(/\/types\/(.+)$/);
        const typeName = match ? match[1] : result;
        // Create deeplink to type (with 'type-' prefix)
        return `[${typeName}](#type-${typeName.toLowerCase()})`;
      }
      // Handle "shared:SomeType" format - link to shared types page
      if (result.includes('shared:')) {
        const typeName = result.replace('shared:', '');
        return `[${typeName}](/api-docs/api/shared#type-${typeName.toLowerCase()})`;
      }
      // Special case: agePolicy property should link to shared type even if defined as string
      if (propertyName === 'agePolicy' && result === 'string') {
        return `[AgePolicy](/api/shared#type-agepolicy)`;
      }
      // Map "object" to "FireboltObject" for C++ display
      if (result === 'object') {
        return 'FireboltObject';
      }
      return result;
    }
    if (typeof result === 'object') {
      // First check if this is a param/prop object with a type field
      const typeValue = result.type;
      const itemsValue = result.items;
      const refValue = result.$ref;
      const propName = result.name || propertyName;

      // Handle inline object types (from action results)
      if (typeValue === 'object' && result.properties && actionName) {
        const typeName = getResultModelName(actionName);
        return `[${typeName}](#type-${typeName.toLowerCase()})`;
      }
      if (typeValue === 'object' && result.properties && propertyName) {
        const typeName = propertyName.charAt(0).toUpperCase() + propertyName.slice(1);
        return `[${typeName}](#type-${typeName.toLowerCase()})`;
      }

      // Handle direct $ref (like Accessibility pattern): { $ref: "#/types/TypeName" }
      if (refValue) {
        const ref = refValue;
        if (typeof ref === 'string') {
          if (ref.includes('shared:')) {
            const typeName = ref.replace('shared:', '');
            return `[${typeName}](/api/shared#type-${typeName.toLowerCase()})`;
          }
          const match = ref.match(/\/types\/(.+)$/);
          const typeName = match ? match[1] : ref;
          // Create deeplink to type (with 'type-' prefix)
          return `[${typeName}](#type-${typeName.toLowerCase()})`;
        }
        // If it's a YAML reference, try to convert to string
        try {
          const refStr = String(ref);
          if (refStr.includes('shared:')) {
            const typeName = refStr.replace('shared:', '');
            return `[${typeName}](/api/shared#type-${typeName.toLowerCase()})`;
          }
          const match = refStr.match(/\/types\/(.+)$/);
          const typeName = match ? match[1] : refStr;
          return `[${typeName}](#type-${typeName.toLowerCase()})`;
        } catch {
          return 'FireboltObject';
        }
      }
      if (typeValue) {
        if (typeof typeValue === 'string') {
          // Direct type string like "bool", "string", etc.
          const baseType = typeValue;
          // Special case: agePolicy property should link to shared type even if defined as string
          if (propName === 'agePolicy' && baseType === 'string') {
            return `[AgePolicy](/api/shared#type-agepolicy)`;
          }
          // Map "object" to "FireboltObject" for C++ display
          if (baseType === 'object') {
            return 'FireboltObject';
          }
          // Handle array with items at the top level
          if (itemsValue) {
            const itemsType = formatReturnType(itemsValue);
            return `${itemsType}[]`;
          }
          return baseType;
        }
        if (typeof typeValue === 'object') {
          // Handle nested { $ref: "..." }
          if (typeValue.$ref) {
            const ref = typeValue.$ref;
            if (typeof ref === 'string') {
              if (ref.includes('shared:')) {
                const typeName = ref.replace('shared:', '');
                return `[${typeName}](/api/shared#type-${typeName.toLowerCase()})`;
              }
              const match = ref.match(/\/types\/(.+)$/);
              const typeName = match ? match[1] : ref;
              // Create deeplink to type (with 'type-' prefix)
              return `[${typeName}](#type-${typeName.toLowerCase()})`;
            }
            // Handle case where $ref is still an object due to YAML parsing
            if (ref && typeof ref === 'object' && ref.$ref) {
              const refStr = ref.$ref;
              if (refStr.includes('shared:')) {
                const typeName = refStr.replace('shared:', '');
                return `[${typeName}](/api/shared#type-${typeName.toLowerCase()})`;
              }
              const match = refStr.match(/\/types\/(.+)$/);
              const typeName = match ? match[1] : refStr;
              return `[${typeName}](#type-${typeName.toLowerCase()})`;
            }
          }
          // Handle nested { type: "bool", items: "string" } for arrays
          if (typeValue.type) {
            const baseType = typeValue.type;
            const items = typeValue.items;
            if (items) {
              const itemsType = formatReturnType(items);
              return `${itemsType}[]`;
            }
            // Map "object" to "FireboltObject" for C++ display
            if (baseType === 'object') {
              return 'FireboltObject';
            }
            return baseType;
          }
        }
        return typeValue;
      }
      // For complex objects, return FireboltObject
      return 'FireboltObject';
    }
    return typeof result;
  }
  function formatReturnType(result, propertyName = null, actionName = null) {
    if (!result) return 'void';
    if (typeof result === 'string') {
      // Handle "#/types/SomeType" format
      if (result.includes('#/types/')) {
        const match = result.match(/\/types\/(.+)$/);
        const typeName = match ? match[1] : result;
        // Create deeplink to type (with 'type-' prefix)
        return `[${typeName}](#type-${typeName.toLowerCase()})`;
      }
      // Handle "shared:SomeType" format - link to shared types page
      if (result.includes('shared:')) {
        const typeName = result.replace('shared:', '');
        return `[${typeName}](/api/shared#type-${typeName.toLowerCase()})`;
      }
      // Special case: agePolicy property should link to shared type even if defined as string
      if (propertyName === 'agePolicy' && result === 'string') {
        return `[AgePolicy](/api/shared#type-agepolicy)`;
      }
      return result;
    }
    if (typeof result === 'object') {
      // First check if this is a param/prop object with a type field
      const typeValue = result.type;
      const itemsValue = result.items;
      const refValue = result.$ref;
      const propName = result.name || propertyName;

      // Handle inline object types (from action results)
      if (typeValue === 'object' && result.properties && actionName) {
        const typeName = getResultModelName(actionName);
        return `[${typeName}](#type-${typeName.toLowerCase()})`;
      }
      if (typeValue === 'object' && result.properties && propertyName) {
        const typeName = propertyName.charAt(0).toUpperCase() + propertyName.slice(1);
        return `[${typeName}](#type-${typeName.toLowerCase()})`;
      }

      // Handle direct $ref (like Accessibility pattern): { $ref: "#/types/TypeName" }
      if (refValue) {
        const ref = refValue;
        if (typeof ref === 'string') {
          if (ref.includes('shared:')) {
            const typeName = ref.replace('shared:', '');
            return `[${typeName}](/api/shared#type-${typeName.toLowerCase()})`;
          }
          const match = ref.match(/\/types\/(.+)$/);
          const typeName = match ? match[1] : ref;
          // Create deeplink to type (with 'type-' prefix)
          return `[${typeName}](#type-${typeName.toLowerCase()})`;
        }
        // If it's a YAML reference, try to convert to string
        try {
          const refStr = String(ref);
          if (refStr.includes('shared:')) {
            const typeName = refStr.replace('shared:', '');
            return `[${typeName}](/api/shared#type-${typeName.toLowerCase()})`;
          }
          const match = refStr.match(/\/types\/(.+)$/);
          const typeName = match ? match[1] : refStr;
          return `[${typeName}](#type-${typeName.toLowerCase()})`;
        } catch {
          return 'object';
        }
      }
      if (typeValue) {
        if (typeof typeValue === 'string') {
          // Direct type string like "bool", "string", etc.
          const baseType = typeValue;
          // Special case: agePolicy property should link to shared type even if defined as string
          if (propName === 'agePolicy' && baseType === 'string') {
            return `[AgePolicy](/api/shared#type-agepolicy)`;
          }
          // Handle array with items at the top level
          if (itemsValue) {
            const itemsType = formatReturnType(itemsValue);
            return `${itemsType}[]`;
          }
          return baseType;
        }
        if (typeof typeValue === 'object') {
          // Handle nested { $ref: "..." }
          if (typeValue.$ref) {
            const ref = typeValue.$ref;
            if (typeof ref === 'string') {
              if (ref.includes('shared:')) {
                const typeName = ref.replace('shared:', '');
                return `[${typeName}](/api/shared#type-${typeName.toLowerCase()})`;
              }
              const match = ref.match(/\/types\/(.+)$/);
              const typeName = match ? match[1] : ref;
              // Create deeplink to type (with 'type-' prefix)
              return `[${typeName}](#type-${typeName.toLowerCase()})`;
            }
            // Handle case where $ref is still an object due to YAML parsing
            if (ref && typeof ref === 'object' && ref.$ref) {
              const refStr = ref.$ref;
              if (refStr.includes('shared:')) {
                const typeName = refStr.replace('shared:', '');
                return `[${typeName}](/api/shared#type-${typeName.toLowerCase()})`;
              }
              const match = refStr.match(/\/types\/(.+)$/);
              const typeName = match ? match[1] : refStr;
              return `[${typeName}](#type-${typeName.toLowerCase()})`;
            }
          }
          // Handle nested { type: "bool", items: "string" } for arrays
          if (typeValue.type) {
            const baseType = typeValue.type;
            const items = typeValue.items;
            if (items) {
              const itemsType = formatReturnType(items);
              return `${itemsType}[]`;
            }
            return baseType;
          }
        }
        return typeValue;
      }
      // For complex objects, just return 'object' - the examples will show the structure
      return 'object';
    }
    return typeof result;
  }

  // Process Methods (combining properties, actions, and events)
  // Skip for Shared module
  if (moduleName !== 'Shared' && (hasProperties || hasActions || hasEvents)) {
    // For versioned modules, generate separate V1 and V2 sections
    if (isVersioned) {
      // V1 Methods section
      markdown += `## V1 Methods\n\n`;
      
      // Process V1 properties
      const v1Properties = filterByVersion(frontmatter.properties, baseline, baseline);
      if (v1Properties.length > 0) {
        v1Properties.forEach(prop => {
          const displayName = prop.name.charAt(0).toUpperCase() + prop.name.slice(1).toLowerCase();
          markdown += `### ${displayName}\n\n`;
          const cleanDescription = sanitizeText((prop.description || '').replace(/\n/g, ' '));
          markdown += `${cleanDescription}\n\n`;
          if (prop.result) {
            const returnType = formatReturnType(prop.result);
            const displayType = returnType === '[object Object]' ? 'object' : returnType;
            if (displayType.includes('[') && displayType.includes('](')) {
              markdown += `**Returns:** ${displayType}\n\n`;
            } else {
              markdown += `**Returns:** \`${displayType}\`\n\n`;
            }
          }
          const propCppType = mapResultType(prop.result, frontmatter.types || []);
          const propReturnValue = getReturnVarName(propCppType);
          const propMethodName = toPropertyMethod(prop.name);
          const propCall = `${moduleNameLower}.${propMethodName}()`;
          const propAsyncSuccess = propCppType === 'void'
            ? '    // Property value retrieved successfully\n'
            : `    const auto ${propReturnValue} = result.Value();\n    // Use ${propReturnValue}\n`;
          const propSyncSuccess = propCppType === 'void'
            ? '  // Property value retrieved successfully\n'
            : `  const auto ${propReturnValue} = result.Value();\n  // Use ${propReturnValue}\n`;
          markdown += `**Async usage:**\n\n`;
          markdown += `\`\`\`cpp\n${propCall}.Then([](const firebolt::common::FireboltResult<${propCppType}>& result) {\n  if (result.IsSuccess()) {\n${propAsyncSuccess}  }\n});\n\`\`\`\n\n`;
          markdown += `**Sync usage:**\n\n`;
          markdown += `\`\`\`cpp\nauto result = ${propCall}.Get(std::chrono::milliseconds(5000));\nif (result.IsSuccess()) {\n${propSyncSuccess}}\n\`\`\`\n\n`;
        });
      }

      // Process V1 actions
      // Include all actions, but filter out V2-only parameters
      const v1Actions = frontmatter.actions || [];
      if (v1Actions.length > 0) {
        v1Actions.forEach(action => {
          const displayName = isCryptoModule
            ? action.name
            : toTypeCase(action.name);
          markdown += `### ${displayName}\n\n`;
          const cleanDescription = sanitizeText((action.description || '').replace(/\n/g, ' '));
          markdown += `${cleanDescription}\n\n`;
          // Filter out V2-only parameters from V1 section
          const v1Params = action.params ? action.params.filter(param => parseVersionTag(param, baseline) === baseline) : [];
          if (action.params && action.params.length > 0) {
            markdown += `**Parameters:**\n\n`;
            if (v1Params.length === 1) {
              // Single parameter (required or optional)
              const param = v1Params[0];
              const paramType = formatReturnType(param, param.name);

              // Check if this is an inline object with properties
              const isInlineObject = paramType === 'object' || paramType === '[object Object]' ||
                                     (param.type === 'object' && param.properties && param.properties.length > 0);

              let displayType;
              let paramsTypeName;

              if (isInlineObject && param.properties && param.properties.length > 0) {
                // Generate request model type name matching header generator: {ActionName}Params{ParamName}
                const actionNameCapitalized = toTypeCase(action.name);
                const paramNameCapitalized = param.name.charAt(0).toUpperCase() + param.name.slice(1);
                paramsTypeName = `${actionNameCapitalized}Params${paramNameCapitalized}`;
                displayType = `[${paramsTypeName}](#type-${paramsTypeName.toLowerCase()})`;

                // Collect this inline type for documentation
                const inlineTypeKey = `${action.name}_${param.name}`;
                inlineTypes.set(inlineTypeKey, {
                  name: paramsTypeName,
                  kind: 'object',
                  properties: param.properties
                });
              } else {
                displayType = paramType === 'object' ? 'FireboltObject' : paramType;
              }

              const cleanParamDescription = sanitizeText((param.description || '').replace(/\n/g, ' '));
              markdown += `| Parameter | Type | Description |\n`;
              markdown += `|-----------|------|-------------|\n`;
              markdown += `| ${param.name} | ${displayType} | ${cleanParamDescription} |\n`;
            } else if (v1Params.length > 1) {
              // Multiple parameters - show as object
              const paramsTypeName = `${toTypeCase(action.name)}${isCryptoModule ? 'Request' : 'Params'}`;
              markdown += `| Parameter | Type | Description |\n`;
              markdown += `|-----------|------|-------------|\n`;
              markdown += `| params | [${paramsTypeName}](#type-${paramsTypeName.toLowerCase()}) | Request parameters object |\n`;
            }
            markdown += `\n`;
          }
          if (action.result) {
            const cryptoResult = isCryptoModule && cryptoCalls[action.name]
              ? cryptoCalls[action.name].result
              : null;
            const returnType = isCryptoModule
              ? (cryptoResult || 'void')
              : formatReturnType(action.result, null, action.name);
            const displayType = returnType === '[object Object]' ? 'object' : returnType;
            // Don't wrap in backticks if it's a link (contains markdown link syntax)
            if (displayType.includes('[') && displayType.includes('](')) {
              markdown += `**Returns:** ${displayType}\n\n`;
            } else {
              markdown += `**Returns:** \`${displayType}\`\n\n`;
            }
          }
          const actionMethodName = toTypeCase(action.name);
          const actionCppType = action.result && action.result.type === 'object' &&
                                action.result.properties && action.result.properties.length > 0
                                ? getResultModelName(action.name)
                                : mapResultType(action.result, frontmatter.types || []);
          const actionReturnVar = getReturnVarName(actionCppType);
          let paramCode = '';
          // Use only V1 parameters for code examples
          if (v1Params.length === 1) {
            // Single parameter (required or optional) - use as direct argument
            const param = v1Params[0];
            const paramName = param.name;

            // Check if this is an inline object with properties
            const isInlineObject = (param.type === 'object' && param.properties && param.properties.length > 0);

            let paramType;
            let paramsTypeName;

            if (isInlineObject) {
              // Generate request model type name matching header generator: {ActionName}Params{ParamName}
              const actionNameCapitalized = toTypeCase(action.name);
              const paramNameCapitalized = param.name.charAt(0).toUpperCase() + param.name.slice(1);
              paramsTypeName = `${actionNameCapitalized}Params${paramNameCapitalized}`;
              paramType = paramsTypeName;
            } else {
              paramType = getCppType(param, param.name);
            }

            // Use example value if available
            let paramValue = '/* value */';
            if (action.examples && action.examples.length > 0 && action.examples[0].params) {
              const exampleValue = action.examples[0].params[paramName];
              if (exampleValue !== undefined) {
                if (Array.isArray(exampleValue)) {
                  // Handle array values - serialize as C++ initializer list
                  const items = exampleValue.map(item => {
                    if (typeof item === 'string') {
                      return `"${item}"`;
                    }
                    return String(item);
                  });
                  paramValue = `{${items.join(', ')}}`;
                } else if (typeof exampleValue === 'string') {
                  // Check if this is an enum parameter
                  const enumType = (frontmatter.types || []).find(type =>
                    type.kind === 'enum' && sanitizeIdentifier(type.name) === paramType
                  );
                  if (enumType) {
                    // Emit enum value: EnumType::Value
                    paramValue = `${paramType}::${sanitizeIdentifier(exampleValue)}`;
                  } else {
                    paramValue = `"${exampleValue}"`;
                  }
                } else if (paramType === 'FireboltObject' && typeof exampleValue === 'object') {
                  paramValue = `/* JSON object */`;
                } else {
                  paramValue = String(exampleValue);
                }
              }
            }
            // For optional parameters, show default value
            if (!param.required) {
              paramValue = 'std::nullopt';
            }
            paramCode = `${paramValue}`;
          } else if (v1Params.length > 1) {
            // Multiple parameters - use object
            const paramsTypeName = `${toTypeCase(action.name)}${isCryptoModule ? 'Request' : 'Params'}`;
            paramCode = `/* ${paramsTypeName} object */`;
          }

          const actionCall = `${moduleNameLower}.${actionMethodName}(${paramCode})`;
          const asyncSuccess = actionCppType === 'void'
            ? '    // Action completed successfully\n'
            : `    auto value = result.Value();\n    // Use value\n`;
          const syncSuccess = actionCppType === 'void'
            ? '  // Action completed successfully\n'
            : `  auto value = result.Value();\n  // Use value\n`;

          if (isCryptoModule) {
            const sig = cryptoCalls[action.name] || { params: 'req', thenArg: '', result: null };
            const cryptoCall = `crypto->${action.name}(${sig.params})`;
            const thenParam = sig.thenArg ? `${sig.thenArg}` : '';
            const thenBody = sig.thenArg
              ? '  // Use result\n'
              : '  // Operation completed\n';
            markdown += `**Async usage:**\n\n`;
            markdown += `\`\`\`cpp\nauto op = ${cryptoCall};\nop.Then([](${thenParam}) {\n${thenBody}});\nop.OnError([](firebolt::crypto::CryptoError error) {\n  // Handle error: firebolt::crypto::toString(error)\n});\n\`\`\`\n\n`;
            markdown += `**Sync usage:**\n\n`;
            markdown += `\`\`\`cpp\nauto op = ${cryptoCall};\nuint8_t payload[4096];\nsize_t size = sizeof(payload);\nif (op.get(payload, &size, 5000)) {\n  // Success; payload holds the raw response bytes\n} else if (auto err = op.getError()) {\n  // Failed: firebolt::crypto::toString(*err)\n}\n\`\`\`\n\n`;
          } else {
            markdown += `**Async usage:**\n\n`;
            markdown += `\`\`\`cpp\n${actionCall}.Then([](const firebolt::common::FireboltResult<${actionCppType}>& result) {\n  if (result.IsSuccess()) {\n${asyncSuccess}  }\n});\n\`\`\`\n\n`;
            markdown += `**Sync usage:**\n\n`;
            markdown += `\`\`\`cpp\nauto result = ${actionCall}.Get(std::chrono::milliseconds(5000));\nif (result.IsSuccess()) {\n${syncSuccess}}\n\`\`\`\n\n`;
          }
        });
      }

      // Process V1 events
      const v1Events = filterByVersion(frontmatter.events, baseline, baseline);
      if (v1Events.length > 0) {
        v1Events.forEach(event => {
          const displayName = event.name.charAt(0).toUpperCase() + event.name.slice(1).toLowerCase();
          markdown += `### ${displayName}\n\n`;
          const cleanDescription = sanitizeText((event.description || '').replace(/\n/g, ' '));
          markdown += `${cleanDescription}\n\n`;
          markdown += `**Parameters:**\n\n`;
          markdown += `| Parameter | Type | Description |\n`;
          markdown += `|-----------|------|-------------|\n`;
          let dataType = 'void';
          if (event.result || event.payload) {
            dataType = formatReturnType(event.payload || event.result, null, null);
          }
          let displayDataType = dataType === '[object Object]' ? 'object' : dataType;
          // If this is an inline object payload, link to the payload type
          if (event.payload && event.payload.type === 'object' && event.payload.properties) {
            const payloadTypeName = getPayloadModelName(event.name);
            displayDataType = `[${payloadTypeName}](#type-${payloadTypeName.toLowerCase()})`;
          }
          markdown += `| data | ${displayDataType} | Event payload data |\n`;
          markdown += `| cancelled | bool | True if the listener was cancelled by the platform |\n`;
          markdown += `\n`;
          const payload = event.payload || event.result;
          const codeDataType = payload && payload.type === 'object' &&
                                payload.properties && payload.properties.length > 0
                                ? getPayloadModelName(event.name)
                                : getCppType(payload);
          markdown += `**Async usage:**\n\n`;
          markdown += `\`\`\`cpp\nauto subscription = ${moduleNameLower}.${toEventMethod(event.name)}([](const ${codeDataType}& data, bool cancelled) {\n  if (!cancelled) {\n    // Handle event\n  }\n});\n\`\`\`\n\n`;
          markdown += `**Sync usage:**\n\n`;
          markdown += `\`\`\`cpp\nauto subscription = ${moduleNameLower}.${toEventMethod(event.name)}([](const ${codeDataType}& data, bool cancelled) {\n  if (!cancelled) {\n    // Handle event\n  }\n});\n\`\`\`\n\n`;
        });
      }

      // V2 Methods section
      markdown += `## V2 Methods\n\n`;
      markdown += `*V2 includes all V1 features via inheritance. This section shows V2-specific additions.*\n\n`;
      
      // Process V2 properties
      const v2Properties = filterByVersion(frontmatter.properties, maxVersion, baseline);
      if (v2Properties.length > 0) {
        v2Properties.forEach(prop => {
          const displayName = prop.name.charAt(0).toUpperCase() + prop.name.slice(1).toLowerCase();
          markdown += `### ${displayName} [V2 only]\n\n`;
          const cleanDescription = sanitizeText((prop.description || '').replace(/\n/g, ' '));
          markdown += `${cleanDescription}\n\n`;
          if (prop.result) {
            const returnType = formatReturnType(prop.result);
            const displayType = returnType === '[object Object]' ? 'object' : returnType;
            if (displayType.includes('[') && displayType.includes('](')) {
              markdown += `**Returns:** ${displayType}\n\n`;
            } else {
              markdown += `**Returns:** \`${displayType}\`\n\n`;
            }
          }
          const propCppType = mapResultType(prop.result, frontmatter.types || []);
          const propReturnValue = getReturnVarName(propCppType);
          const propMethodName = toPropertyMethod(prop.name);
          const propCall = `${moduleNameLower}V2.${propMethodName}()`;
          const propAsyncSuccess = propCppType === 'void'
            ? '    // Property value retrieved successfully\n'
            : `    const auto ${propReturnValue} = result.Value();\n    // Use ${propReturnValue}\n`;
          const propSyncSuccess = propCppType === 'void'
            ? '  // Property value retrieved successfully\n'
            : `  const auto ${propReturnValue} = result.Value();\n  // Use ${propReturnValue}\n`;
          markdown += `**Async usage:**\n\n`;
          markdown += `\`\`\`cpp\n${propCall}.Then([](const firebolt::common::FireboltResult<${propCppType}>& result) {\n  if (result.IsSuccess()) {\n${propAsyncSuccess}  }\n});\n\`\`\`\n\n`;
          markdown += `**Sync usage:**\n\n`;
          markdown += `\`\`\`cpp\nauto result = ${propCall}.Get(std::chrono::milliseconds(5000));\nif (result.IsSuccess()) {\n${propSyncSuccess}}\n\`\`\`\n\n`;
        });
      }

      // Process V2 actions
      const v2Actions = filterByVersion(frontmatter.actions, maxVersion, baseline);
      if (v2Actions.length > 0) {
        v2Actions.forEach(action => {
          const displayName = isCryptoModule
            ? action.name
            : toTypeCase(action.name);
          const actionVersion = parseVersionTag(action, baseline);
          const badge = actionVersion === maxVersion ? ' [V2 only]' : '';
          // For V2 actions, use versioned action name (e.g., WatchedV2)
          // Crypto interface methods keep their names across versions
          const versionedActionName = actionVersion === maxVersion && !isCryptoModule ? `${displayName}V2` : displayName;
          markdown += `### ${versionedActionName}${badge}\n\n`;
          const cleanDescription = sanitizeText((action.description || '').replace(/\n/g, ' '));
          markdown += `${cleanDescription}\n\n`;
          if (action.params && action.params.length > 0) {
            markdown += `**Parameters:**\n\n`;
            markdown += `| Parameter | Type | Description |\n`;
            markdown += `|-----------|------|-------------|\n`;
            
            // If there are multiple parameters, use a single Params type deeplink
            if (action.params.length > 1) {
              const paramsSuffix = isCryptoModule ? 'Request' : 'Params';
              const paramsTypeName = actionVersion === maxVersion ? `${toTypeCase(action.name)}${paramsSuffix}V2` : `${toTypeCase(action.name)}${paramsSuffix}`;
              markdown += `| params | [${paramsTypeName}](#type-${paramsTypeName.toLowerCase()}) | Request parameters object |\n`;
            } else {
              // Single parameter - show it directly
              action.params.forEach(param => {
                const paramType = formatReturnType(param, param.name);
                const paramVersion = parseVersionTag(param, baseline);
                const paramBadge = paramVersion === maxVersion ? ' [V2 only]' : '';
                // For V2 parameters, use versioned type name if it references a type
                let displayType = paramType;
                if (paramVersion === maxVersion && param.$ref && param.$ref.startsWith('#/types/')) {
                  const typeName = param.$ref.replace('#/types/', '');
                  const versionedTypeName = getVersionedTypeName(toTypeCase(typeName), maxVersion, baseline);
                  displayType = `[${versionedTypeName}](#type-${versionedTypeName.toLowerCase()})`;
                } else if (paramType === 'object' || paramType === '[object Object]') {
                  displayType = 'FireboltObject';
                }
                const cleanParamDescription = sanitizeText((param.description || '').replace(/\n/g, ' '));
                markdown += `| ${param.name}${paramBadge} | ${displayType} | ${cleanParamDescription} |\n`;
              });
            }
            markdown += `\n`;
          }
          if (action.result) {
            const cryptoResult = isCryptoModule && cryptoCalls[action.name]
              ? cryptoCalls[action.name].result
              : null;
            const returnType = isCryptoModule
              ? (cryptoResult || 'void')
              : formatReturnType(action.result, null, action.name);
            const displayType = returnType === '[object Object]' ? 'object' : returnType;
            if (displayType.includes('[') && displayType.includes('](')) {
              markdown += `**Returns:** ${displayType}\n\n`;
            } else {
              markdown += `**Returns:** \`${displayType}\`\n\n`;
            }
          }
          const actionMethodName = toTypeCase(action.name);
          const actionCppType = action.result && action.result.type === 'object' &&
                                action.result.properties && action.result.properties.length > 0
                                ? getResultModelName(action.name)
                                : mapResultType(action.result, frontmatter.types || []);
          const actionReturnVar = getReturnVarName(actionCppType);
          let paramCode = '/* params */';
          const actionCall = `${moduleNameLower}V2.${actionMethodName}(${paramCode})`;
          const asyncSuccess = actionCppType === 'void'
            ? '    // Action completed successfully\n'
            : `    auto value = result.Value();\n    // Use value\n`;
          const syncSuccess = actionCppType === 'void'
            ? '  // Action completed successfully\n'
            : `  auto value = result.Value();\n  // Use value\n`;

          if (isCryptoModule) {
            const sig = cryptoCalls[action.name] || { params: 'req', thenArg: '', result: null };
            const cryptoCall = `cryptoV2->${action.name}(${sig.params})`;
            const thenParam = sig.thenArg ? `${sig.thenArg}` : '';
            const thenBody = sig.thenArg
              ? '  // Use result\n'
              : '  // Operation completed\n';
            markdown += `**Async usage:**\n\n`;
            markdown += `\`\`\`cpp\nauto op = ${cryptoCall};\nop.Then([](${thenParam}) {\n${thenBody}});\nop.OnError([](firebolt::crypto::CryptoError error) {\n  // Handle error: firebolt::crypto::toString(error)\n});\n\`\`\`\n\n`;
            markdown += `**Sync usage:**\n\n`;
            markdown += `\`\`\`cpp\nauto op = ${cryptoCall};\nuint8_t payload[4096];\nsize_t size = sizeof(payload);\nif (op.get(payload, &size, 5000)) {\n  // Success; payload holds the raw response bytes\n} else if (auto err = op.getError()) {\n  // Failed: firebolt::crypto::toString(*err)\n}\n\`\`\`\n\n`;
          } else {
            markdown += `**Async usage:**\n\n`;
            markdown += `\`\`\`cpp\n${actionCall}.Then([](const firebolt::common::FireboltResult<${actionCppType}>& result) {\n  if (result.IsSuccess()) {\n${asyncSuccess}  }\n});\n\`\`\`\n\n`;
            markdown += `**Sync usage:**\n\n`;
            markdown += `\`\`\`cpp\nauto result = ${actionCall}.Get(std::chrono::milliseconds(5000));\nif (result.IsSuccess()) {\n${syncSuccess}}\n\`\`\`\n\n`;
          }
        });
      }

      // Process V2 events
      const v2Events = filterByVersion(frontmatter.events, maxVersion, baseline);
      if (v2Events.length > 0) {
        v2Events.forEach(event => {
          const displayName = event.name.charAt(0).toUpperCase() + event.name.slice(1).toLowerCase();
          markdown += `### ${displayName} [V2 only]\n\n`;
          const cleanDescription = sanitizeText((event.description || '').replace(/\n/g, ' '));
          markdown += `${cleanDescription}\n\n`;
          markdown += `**Parameters:**\n\n`;
          markdown += `| Parameter | Type | Description |\n`;
          markdown += `|-----------|------|-------------|\n`;
          let dataType = 'void';
          if (event.result || event.payload) {
            dataType = formatReturnType(event.payload || event.result, null, null);
          }
          let displayDataType = dataType === '[object Object]' ? 'object' : dataType;
          // If this is an inline object payload, link to the payload type
          if (event.payload && event.payload.type === 'object' && event.payload.properties) {
            const payloadTypeName = getPayloadModelName(event.name);
            displayDataType = `[${payloadTypeName}](#type-${payloadTypeName.toLowerCase()})`;
          }
          markdown += `| data | ${displayDataType} | Event payload data |\n`;
          markdown += `| cancelled | bool | True if the listener was cancelled by the platform |\n`;
          markdown += `\n`;
          const payload = event.payload || event.result;
          const codeDataType = payload && payload.type === 'object' &&
                                payload.properties && payload.properties.length > 0
                                ? getPayloadModelName(event.name)
                                : getCppType(payload);
          markdown += `**Async usage:**\n\n`;
          markdown += `\`\`\`cpp\nauto subscription = ${moduleNameLower}V2.${toEventMethod(event.name)}([](const ${codeDataType}& data, bool cancelled) {\n  if (!cancelled) {\n    // Handle event\n  }\n});\n\`\`\`\n\n`;
          markdown += `**Sync usage:**\n\n`;
          markdown += `\`\`\`cpp\nauto subscription = ${moduleNameLower}V2.${toEventMethod(event.name)}([](const ${codeDataType}& data, bool cancelled) {\n  if (!cancelled) {\n    // Handle event\n  }\n});\n\`\`\`\n\n`;
        });
      }
    } else {
      // Single version - generate single Methods section
      markdown += `## Methods\n\n`;

      // Process properties
      if (hasProperties) {
        frontmatter.properties.forEach(prop => {
          const displayName = prop.name.charAt(0).toUpperCase() + prop.name.slice(1).toLowerCase();
          markdown += `### ${displayName}\n\n`;
          const cleanDescription = sanitizeText((prop.description || '').replace(/\n/g, ' '));
          markdown += `${cleanDescription}\n\n`;
          if (prop.result) {
            const returnType = formatReturnType(prop.result);
            const displayType = returnType === '[object Object]' ? 'object' : returnType;
            if (displayType.includes('[') && displayType.includes('](')) {
              markdown += `**Returns:** ${displayType}\n\n`;
            } else {
              markdown += `**Returns:** \`${displayType}\`\n\n`;
            }
          }
          const propCppType = mapResultType(prop.result, frontmatter.types || []);
          const propReturnValue = getReturnVarName(propCppType);
          const propMethodName = toPropertyMethod(prop.name);
          const propCall = `${moduleNameLower}.${propMethodName}()`;
          const propAsyncSuccess = propCppType === 'void'
            ? '    // Property value retrieved successfully\n'
            : `    const auto ${propReturnValue} = result.Value();\n    // Use ${propReturnValue}\n`;
          const propSyncSuccess = propCppType === 'void'
            ? '  // Property value retrieved successfully\n'
            : `  const auto ${propReturnValue} = result.Value();\n  // Use ${propReturnValue}\n`;
          markdown += `**Async usage:**\n\n`;
          markdown += `\`\`\`cpp\n${propCall}.Then([](const firebolt::common::FireboltResult<${propCppType}>& result) {\n  if (result.IsSuccess()) {\n${propAsyncSuccess}  }\n});\n\`\`\`\n\n`;
          markdown += `**Sync usage:**\n\n`;
          markdown += `\`\`\`cpp\nauto result = ${propCall}.Get(std::chrono::milliseconds(5000));\nif (result.IsSuccess()) {\n${propSyncSuccess}}\n\`\`\`\n\n`;
          if (prop.examples && prop.examples.length > 0) {
            markdown += `**Example Response:**\n\n`;
            prop.examples.forEach(example => {
              markdown += `${example.description || ''}:\n\n`;
              if (example.result !== undefined) {
                markdown += `\`\`\`json\n${JSON.stringify(example.result, null, 2)}\n\`\`\`\n\n`;
              }
            });
          }
        });
      }

      // Process actions
      if (hasActions) {
        frontmatter.actions.forEach(action => {
          const displayName = isCryptoModule
            ? action.name
            : action.name.charAt(0).toUpperCase() + action.name.slice(1).toLowerCase();
          markdown += `### ${displayName}\n\n`;
          // Replace newlines in description with spaces and sanitize special chars
          const cleanDescription = sanitizeText((action.description || '').replace(/\n/g, ' '));
          markdown += `${cleanDescription}\n\n`;
          if (action.params && action.params.length > 0) {
            markdown += `**Parameters:**\n\n`;

            // Determine parameter pattern based on new header structure
            if (action.params.length === 1) {
              // Single parameter (required or optional)
              const param = action.params[0];
              const paramType = formatReturnType(param, param.name);

              // Check if this is an inline object with properties
              const isInlineObject = paramType === 'object' || paramType === '[object Object]' ||
                                     (param.type === 'object' && param.properties && param.properties.length > 0);

              let displayType;
              let paramsTypeName;

              if (isInlineObject && param.properties && param.properties.length > 0) {
                // Generate request model type name matching header generator: {ActionName}Params{ParamName}
                const actionNameCapitalized = action.name.charAt(0).toUpperCase() + action.name.slice(1);
                const paramNameCapitalized = param.name.charAt(0).toUpperCase() + param.name.slice(1);
                paramsTypeName = `${actionNameCapitalized}Params${paramNameCapitalized}`;
                displayType = `[${paramsTypeName}](#type-${paramsTypeName.toLowerCase()})`;

                // Collect this inline type for documentation
                const inlineTypeKey = `${action.name}_${param.name}`;
                inlineTypes.set(inlineTypeKey, {
                  name: paramsTypeName,
                  kind: 'object',
                  properties: param.properties
                });
              } else {
                displayType = paramType === 'object' ? 'FireboltObject' : paramType;
              }

              const cleanParamDescription = sanitizeText((param.description || '').replace(/\n/g, ' '));
              markdown += `| Parameter | Type | Description |\n`;
              markdown += `|-----------|------|-------------|\n`;
              markdown += `| ${param.name} | ${displayType} | ${cleanParamDescription} |\n`;
            } else {
              // Multiple parameters - show as object
              const paramsTypeName = `${toTypeCase(action.name)}${isCryptoModule ? 'Request' : 'Params'}`;
              markdown += `| Parameter | Type | Description |\n`;
              markdown += `|-----------|------|-------------|\n`;
              markdown += `| params | [${paramsTypeName}](#type-${paramsTypeName.toLowerCase()}) | Request parameters object |\n`;
            }
            markdown += `\n`;
          }
          if (action.result) {
            const cryptoResult = isCryptoModule && cryptoCalls[action.name]
              ? cryptoCalls[action.name].result
              : null;
            const returnType = isCryptoModule
              ? (cryptoResult || 'void')
              : formatReturnType(action.result, null, action.name);
            const displayType = returnType === '[object Object]' ? 'object' : returnType;
            // Don't wrap in backticks if it's a link (contains markdown link syntax)
            if (displayType.includes('[') && displayType.includes('](')) {
              markdown += `**Returns:** ${displayType}\n\n`;
            } else {
              markdown += `**Returns:** \`${displayType}\`\n\n`;
            }
          }
          // Generate C++ usage example
          const actionMethodName = toPascalCase(action.name);
          // Use named result model for inline object results
          const actionCppType = action.result && action.result.type === 'object' &&
                                action.result.properties && action.result.properties.length > 0
                                ? getResultModelName(action.name)
                                : mapResultType(action.result, frontmatter.types || []);
          const actionReturnVar = getReturnVarName(actionCppType);

          // Generate parameter code
          let paramCode = '';
          if (action.params && action.params.length > 0) {
            if (action.params.length === 1) {
              // Single parameter (required or optional) - use as direct argument
              const param = action.params[0];
              const paramName = param.name;

              // Check if this is an inline object with properties
              const isInlineObject = (param.type === 'object' && param.properties && param.properties.length > 0);

              let paramType;
              let paramsTypeName;

              if (isInlineObject) {
                // Generate request model type name matching header generator: {ActionName}Params{ParamName}
                const actionNameCapitalized = action.name.charAt(0).toUpperCase() + action.name.slice(1);
                const paramNameCapitalized = param.name.charAt(0).toUpperCase() + param.name.slice(1);
                paramsTypeName = `${actionNameCapitalized}Params${paramNameCapitalized}`;
                paramType = paramsTypeName;
              } else {
                paramType = getCppType(param, param.name);
              }

              // Use example value if available
              let paramValue = '/* value */';
              if (action.examples && action.examples.length > 0 && action.examples[0].params) {
                const exampleValue = action.examples[0].params[paramName];
                if (exampleValue !== undefined) {
                  if (Array.isArray(exampleValue)) {
                    // Handle array values - serialize as C++ initializer list
                    const items = exampleValue.map(item => {
                      if (typeof item === 'string') {
                        return `"${item}"`;
                      }
                      return String(item);
                    });
                    paramValue = `{${items.join(', ')}}`;
                  } else if (typeof exampleValue === 'string') {
                    // Check if this is an enum parameter
                    const enumType = (frontmatter.types || []).find(type =>
                      type.kind === 'enum' && sanitizeIdentifier(type.name) === paramType
                    );
                    if (enumType) {
                      // Emit enum value: EnumType::Value
                      paramValue = `${paramType}::${sanitizeIdentifier(exampleValue)}`;
                    } else {
                      paramValue = `"${exampleValue}"`;
                    }
                  } else if (paramType === 'FireboltObject' && typeof exampleValue === 'object') {
                    paramValue = `/* JSON object */`;
                  } else {
                    paramValue = String(exampleValue);
                  }
                }
              }
              // For optional parameters, show default value
              if (!param.required) {
                paramValue = 'std::nullopt';
              }
              paramCode = `${paramValue}`;
            } else {
              // Multiple parameters - use object
              const paramsTypeName = `${toTypeCase(action.name)}${isCryptoModule ? 'Request' : 'Params'}`;
              paramCode = `/* ${paramsTypeName} object */`;
            }
          }

          const actionCall = `${moduleNameLower}.${actionMethodName}(${paramCode})`;
          const asyncSuccess = actionCppType === 'void'
            ? '    // Action completed successfully\n'
            : `    auto value = result.Value();\n    // Use value\n`;
          const syncSuccess = actionCppType === 'void'
            ? '  // Action completed successfully\n'
            : `  auto value = result.Value();\n  // Use value\n`;

          if (isCryptoModule) {
            const sig = cryptoCalls[action.name] || { params: 'req', thenArg: '', result: null };
            const cryptoCall = `crypto->${action.name}(${sig.params})`;
            const thenParam = sig.thenArg ? `${sig.thenArg}` : '';
            const thenBody = sig.thenArg
              ? '  // Use result\n'
              : '  // Operation completed\n';
            markdown += `**Async usage:**\n\n`;
            markdown += `\`\`\`cpp\nauto op = ${cryptoCall};\nop.Then([](${thenParam}) {\n${thenBody}});\nop.OnError([](firebolt::crypto::CryptoError error) {\n  // Handle error: firebolt::crypto::toString(error)\n});\n\`\`\`\n\n`;
            markdown += `**Sync usage:**\n\n`;
            markdown += `\`\`\`cpp\nauto op = ${cryptoCall};\nuint8_t payload[4096];\nsize_t size = sizeof(payload);\nif (op.get(payload, &size, 5000)) {\n  // Success; payload holds the raw response bytes\n} else if (auto err = op.getError()) {\n  // Failed: firebolt::crypto::toString(*err)\n}\n\`\`\`\n\n`;
          } else {
            markdown += `**Async usage:**\n\n`;
            markdown += `\`\`\`cpp\n${actionCall}.Then([](const firebolt::common::FireboltResult<${actionCppType}>& result) {\n  if (result.IsSuccess()) {\n${asyncSuccess}  }\n});\n\`\`\`\n\n`;
            markdown += `**Sync usage:**\n\n`;
            markdown += `\`\`\`cpp\nauto result = ${actionCall}.Get(std::chrono::milliseconds(5000));\nif (result.IsSuccess()) {\n${syncSuccess}}\n\`\`\`\n\n`;
          }
        });
      }

      // Process events (only explicit events from the spec)
      if (hasEvents) {
        frontmatter.events.forEach(event => {
          const displayName = event.name.charAt(0).toUpperCase() + event.name.slice(1).toLowerCase();
          markdown += `### ${displayName}\n\n`;
          // Replace newlines in description with spaces and sanitize special chars
          const cleanDescription = sanitizeText((event.description || '').replace(/\n/g, ' '));
          markdown += `${cleanDescription}\n\n`;
          // Always show data and cancelled parameters for events
          markdown += `**Parameters:**\n\n`;
          markdown += `| Parameter | Type | Description |\n`;
          markdown += `|-----------|------|-------------|\n`;
          // Add data parameter
          let dataType = 'void';
          if (event.result) {
            dataType = formatReturnType(event.payload, null, null);
          } else if (event.payload) {
            dataType = formatReturnType(event.payload, null, null);
          }
          let displayDataType = dataType === '[object Object]' ? 'object' : dataType;
          // If this is an inline object payload, link to the payload type
          if (event.payload && event.payload.type === 'object' && event.payload.properties) {
            const payloadTypeName = getPayloadModelName(event.name);
            displayDataType = `[${payloadTypeName}](#type-${payloadTypeName.toLowerCase()})`;
          }
          markdown += `| data | ${displayDataType} | Event payload data |\n`;
          // Add cancelled parameter
          markdown += `| cancelled | bool | True if the listener was cancelled by the platform |\n`;
          markdown += `\n`;
          // Use named payload model for inline object payloads
          const payload = event.payload || event.result;
          const codeDataType = payload && payload.type === 'object' &&
                                payload.properties && payload.properties.length > 0
                                ? getPayloadModelName(event.name)
                                : getCppType(payload);
          // Generate C++ usage example
          markdown += `**Async usage:**\n\n`;
          markdown += `\`\`\`cpp\nauto subscription = ${moduleNameLower}.${toEventMethod(event.name)}([](const ${codeDataType}& data, bool cancelled) {\n  if (!cancelled) {\n    // Handle event\n  }\n});\n\`\`\`\n\n`;
          markdown += `**Sync usage:**\n\n`;
          markdown += `\`\`\`cpp\nauto subscription = ${moduleNameLower}.${toEventMethod(event.name)}([](const ${codeDataType}& data, bool cancelled) {\n  if (!cancelled) {\n    // Handle event\n  }\n});\n\`\`\`\n\n`;
        });
      }
    }

    // Note: Auto-generating property change events is disabled because
    // the C++ headers do not expose subscriptions for all properties.
    // Only explicit events from the spec are documented, matching the header generator.
    
  }

  // Helper to collect Params types from actions
  function collectParamsTypes() {
    if (!frontmatter.actions) return;
    
    frontmatter.actions.forEach(action => {
      if (action.params && action.params.length > 0) {
        const hasOptionalParams = action.params.some(p => p.required === false);
        const hasMultipleParams = action.params.length > 1;
        
        // Only create a Params type if there are multiple params or optional params
        if (hasMultipleParams || hasOptionalParams) {
          const paramsTypeName = `${toTypeCase(action.name)}${isCryptoModule ? 'Request' : 'Params'}`;
          
          if (!inlineTypes.has(paramsTypeName)) {
            // For baseline Params type, filter out V2-only parameters
            const baselineParams = action.params.filter(param => parseVersionTag(param, baseline) === baseline);
            inlineTypes.set(paramsTypeName, {
              name: paramsTypeName,
              kind: 'object',
              description: `Request parameters for ${action.name}`,
              properties: baselineParams.map(param => ({
                name: param.name,
                type: param.type,
                required: param.required !== false,
                description: param.description || ''
              }))
            });
          }

          // For versioned modules, also create V2 parameter type
          const actionVersion = parseVersionTag(action, baseline);
          if (actionVersion === maxVersion && maxVersion > baseline) {
            const paramsSuffix = isCryptoModule ? 'Request' : 'Params';
            const paramsTypeNameV2 = `${toTypeCase(action.name)}${paramsSuffix}V2`;
            
            if (!inlineTypes.has(paramsTypeNameV2)) {
              inlineTypes.set(paramsTypeNameV2, {
                name: paramsTypeNameV2,
                kind: 'object',
                description: `Request parameters for ${action.name} (V2)`,
                properties: action.params.map(param => ({
                  name: param.name,
                  type: param.type,
                  required: param.required !== false,
                  description: param.description || ''
                }))
              });
            }
          }
        }
      }
    });
  }
  
  collectParamsTypes();
  
  // Collect inline types from action results and event payloads
  
  // Helper to recursively collect nested object types
  function collectNestedTypes(obj, prefix = '') {
    if (!obj || typeof obj !== 'object') return;
    
    if (obj.type === 'object' && obj.properties) {
      const typeName = prefix || obj.name;
      if (typeName && !inlineTypes.has(typeName)) {
        inlineTypes.set(typeName, {
          name: typeName,
          kind: 'object',
          description: obj.description || `Nested object type`,
          properties: obj.properties
        });
      }
      // Recursively collect nested properties
      obj.properties.forEach(prop => {
        if (prop.type === 'object' && prop.properties) {
          collectNestedTypes(prop, prop.name);
        }
      });
    }
  }
  
  // Extract inline types from action results
  if (frontmatter.actions) {
    frontmatter.actions.forEach(action => {
      if (action.result && action.result.type === 'object' && action.result.properties) {
        const typeName = getResultModelName(action.name);
        if (!inlineTypes.has(typeName)) {
          inlineTypes.set(typeName, {
            name: typeName,
            kind: 'object',
            description: `Result type for ${action.name}`,
            properties: action.result.properties
          });
        }
        // Recursively collect nested types
        collectNestedTypes(action.result, typeName);
      }
    });
  }
  
  // Extract inline types from event payloads
  if (frontmatter.events) {
    frontmatter.events.forEach(event => {
      if (event.payload && event.payload.type === 'object' && event.payload.properties) {
        const typeName = getPayloadModelName(event.name);
        if (!inlineTypes.has(typeName)) {
          inlineTypes.set(typeName, {
            name: typeName,
            kind: 'object',
            description: `Payload type for ${event.name}`,
            properties: event.payload.properties
          });
        }
        // Recursively collect nested types
        collectNestedTypes(event.payload, typeName);
      }
    });
  }

  // Process types (both top-level and inline)
  const allTypes = [...(frontmatter.types || [])];
  // Add inline types if not already defined
  inlineTypes.forEach((inlineType, name) => {
    if (!allTypes.find(t => t.name === name)) {
      allTypes.push(inlineType);
    }
  });
  
  if (allTypes.length > 0) {
    markdown += `## Types\n\n`;
    // Filter types: for shared module, only include types that are publicly referenced (e.g., AgePolicy)
    // Exclude internal transport types like ListenResponse and FireboltError
    const typesToInclude = allTypes.filter(type => {
      if (moduleName === 'Shared') {
        // Only include AgePolicy for web documentation
        return type.name === 'AgePolicy';
      }
      return true;
    });

    typesToInclude.forEach(type => {
      // Add version badge for V2 types
      const typeVersion = parseVersionTag(type, baseline);
      const typeBadge = typeVersion === maxVersion && maxVersion > baseline ? ' [V2 only]' : '';
      // Add anchor for deeplinking (prefix with 'type-' to avoid conflicts)
      markdown += `### ${type.name}${typeBadge} {#type-${type.name.toLowerCase()}}\n\n`;
      // Replace newlines in type description with spaces and sanitize special chars
      const cleanTypeDescription = sanitizeText((type.description || '').replace(/\n/g, ' '));
      markdown += `${cleanTypeDescription}\n\n`;
      if (type.kind === 'enum' && type.values && type.values.length > 0) {
        markdown += `**Possible values:**\n\n`;
        type.values.forEach(value => {
          const valueStr = typeof value.id === 'string' ? `"${value.id}"` : value.id;
          // Replace newlines in description with spaces and sanitize special chars
          const cleanValueDescription = sanitizeText((value.description || '').replace(/\n/g, ' '));
          markdown += `- \`${valueStr}\` - ${cleanValueDescription}\n`;
        });
        markdown += `\n`;
      }
      if (type.properties && type.properties.length > 0) {
        markdown += `| Property | Type | Description |\n`;
        markdown += `|----------|------|-------------|\n`;
        type.properties.forEach(prop => {
          // Pass the complete prop object to formatReturnType
          const propType = formatReturnType(prop, prop.name);
          const displayType = propType === 'object' ? 'FireboltObject' : propType;
          // Replace newlines in description with spaces and sanitize special chars
          const cleanDescription = sanitizeText((prop.description || '').replace(/\n/g, ' '));
          markdown += `| ${prop.name} | ${displayType} | ${cleanDescription} |\n`;
        });
        markdown += `\n`;
      }
    });
  }

  // Write output file (convert PascalCase to kebab-case for filename)
  const fileName = moduleName
    .replace(/([a-z])([A-Z])/g, '$1-$2')
    .toLowerCase();
  
  let outputFile;
  if (moduleName === 'Shared') {
    // Shared module goes to docs/api/shared.md
    const sharedOutputDir = path.join(root, 'docs/api');
    if (!fs.existsSync(sharedOutputDir)) {
      fs.mkdirSync(sharedOutputDir, { recursive: true });
    }
    outputFile = path.join(sharedOutputDir, 'shared.md');
  } else if (moduleType === 'extension') {
    // Extension modules go to docs/api/<name>.md (flat structure like firebolt-js-client)
    const extensionOutputDir = path.join(root, 'docs/api');
    if (!fs.existsSync(extensionOutputDir)) {
      fs.mkdirSync(extensionOutputDir, { recursive: true });
    }
    outputFile = path.join(extensionOutputDir, `${fileName}.md`);
  } else {
    // Core modules go to docs/api/<module>.md (flat structure like firebolt-js-client)
    const coreOutputDir = path.join(root, 'docs/api');
    if (!fs.existsSync(coreOutputDir)) {
      fs.mkdirSync(coreOutputDir, { recursive: true });
    }
    outputFile = path.join(coreOutputDir, `${fileName}.md`);
  }
  // Replace any remaining [object Object] with 'object'
  let cleanMarkdown = markdown.replace(/\[object Object\]/g, 'object');
  // Convert type names in backticks to deeplinks (e.g., `ClosedCaptionsSettings` -> `[ClosedCaptionsSettings](#type-closedcaptionssettings)`)
  cleanMarkdown = cleanMarkdown.replace(/`([A-Z][a-zA-Z0-9]+)`/g, (match, typeName) => {
    // Don't convert simple types
    if (['bool', 'string', 'number', 'array', 'object', 'void', 'unsigned'].includes(typeName)) {
      return match;
    }
    return `[${typeName}](#type-${typeName.toLowerCase()})`;
  });
  fs.writeFileSync(outputFile, cleanMarkdown);
  console.log(`  Generated: ${outputFile}`);
});

console.log(`\nConversion complete. Generated ${specFiles.length} documentation files.`);
