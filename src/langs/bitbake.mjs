// Grammar tối giản để tô màu recipe/config BitBake (.bb, .bbappend, .conf)
export default {
  name: 'bitbake',
  scopeName: 'source.bitbake',
  aliases: ['bb', 'bbappend'],
  patterns: [
    { name: 'comment.line.number-sign', match: '#.*$' },
    { name: 'keyword.control', match: '^\\s*(inherit|require|include|addtask|deltask|export|EXPORT_FUNCTIONS|python|fakeroot)\\b' },
    { name: 'keyword.control', match: '\\b(before|after)\\b' },
    { name: 'entity.name.function', match: '^\\s*(?:python\\s+)?(do_[A-Za-z0-9_]+|[a-z_][A-Za-z0-9_]*)(?=\\s*\\(\\)\\s*\\{)' },
    {
      name: 'string.quoted.double',
      begin: '"', end: '"',
      patterns: [
        { name: 'constant.character.escape', match: '\\\\.' },
        { name: 'variable.other', match: '\\$\\{@[^}]*\\}' },
        { name: 'variable.other', match: '\\$\\{[A-Za-z0-9_:\\-]+\\}' },
      ],
    },
    { name: 'variable.other', match: '\\$\\{[A-Za-z0-9_:\\-]+\\}' },
    { name: 'keyword.operator', match: '(\\?\\?=|\\?=|:=|\\+=|=\\+|\\.=|=\\.|=)' },
    { name: 'variable.language', match: '^\\s*[A-Za-z_][A-Za-z0-9_\\-]*(?=(:[A-Za-z0-9_${}\\-]+)*\\s*(\\?\\?=|\\?=|:=|\\+=|=\\+|\\.=|=\\.|=))' },
  ],
};
