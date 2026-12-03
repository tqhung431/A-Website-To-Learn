// Grammar tối giản cho Device Tree Source (.dts, .dtsi)
export default {
  name: 'dts',
  scopeName: 'source.dts',
  aliases: ['devicetree', 'dtsi'],
  patterns: [
    { name: 'comment.line.double-slash', match: '//.*$' },
    { name: 'comment.block', begin: '/\\*', end: '\\*/' },
    { name: 'keyword.control', match: '/(dts-v1|include|plugin|delete-node|delete-property)/' },
    { name: 'keyword.control', match: '^\\s*#include\\b' },
    { name: 'string.quoted.double', begin: '"', end: '"', patterns: [{ name: 'constant.character.escape', match: '\\\\.' }] },
    { name: 'entity.name.label', match: '[A-Za-z_][A-Za-z0-9_]*(?=:\\s)' },
    { name: 'variable.other.reference', match: '&[A-Za-z_][A-Za-z0-9_]*' },
    { name: 'entity.name.tag', match: '[A-Za-z0-9,._+\\-]+(@[0-9a-fA-F,]+)?(?=\\s*\\{)' },
    { name: 'constant.numeric', match: '\\b0x[0-9a-fA-F]+\\b|\\b\\d+\\b' },
    { name: 'variable.other.property', match: '[#A-Za-z0-9,._+\\-]+(?=\\s*[=;])' },
  ],
};
