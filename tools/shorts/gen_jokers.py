#!/usr/bin/env python3
"""쇼츠 자막용 조커 40종 자료 (DOC/design/67): 소스와 언어팩에서 이름 · 레시피 · 능력 글을 뽑아 jokers.json 으로.
  python tools/shorts/gen_jokers.py          (저장소 루트에서)
번호는 -pdshort=N 과 같다: 0~9 기본 조커 (EPDJoker 순서), 10~39 상위 조커.
"""
import csv, json, os, re

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
SRC = os.path.join(ROOT, 'Source', 'ProjectB')
LANGS = ['ko', 'en', 'ja', 'zh-Hans', 'zh-Hant']


def read(p):
    return open(os.path.join(SRC, p), encoding='utf-8-sig').read()


def texts(block):
    return re.findall(r'TEXT\("([^"]*)"\)', block)


def main():
    rows = list(csv.reader(open(os.path.join(ROOT, 'tools', 'lang', 'strings.tsv'), encoding='utf-8'), delimiter='\t'))
    tr = {r[0]: r[:5] for r in rows[1:] if r}

    def all_langs(ko):
        r = tr.get(ko)
        if not r:
            raise SystemExit(f'언어팩에 없음: {ko}')
        return dict(zip(LANGS, r))

    draw = read('PDBoardDraw.h')
    core = read('PDCore.cpp')
    upper_names = texts(re.search(r'inline const TCHAR\* UpperName\(int U\)(.*?)return', draw, re.S).group(1))
    base_names = texts(re.search(r'inline const TCHAR\* JokerName\(int K\)(.*?)if \(', draw, re.S).group(1))
    base_abil = texts(re.search(r'inline const TCHAR\* BaseJokerAbility\(int K\)(.*?)return', draw, re.S).group(1))
    special = dict(re.findall(r'case EPDUpperSpecial::(\w+): return Tr\(TEXT\("([^"]*)"\)\);', draw))
    hand_ko = {'Pair': '원 페어', 'TwoPair': '투 페어', 'Triple': '트리플', 'Straight': '스트레이트', 'Flush': '플러시',
               'FullHouse': '풀하우스', 'Four': '포카드', 'StraightFlush': '스트레이트 플러시', 'Five': '파이브 카드', 'RoyalFlush': '로열 스트레이트 플러시'}
    rec_block = re.search(r'GPDRecipe\[\(int\)EPDJoker::Count\] = \{(.*?)\n\};', core, re.S).group(1)
    recipes = [re.findall(r'EPDHand::(\w+)', line) for line in rec_block.split('\n') if 'EPDHand::' in line]
    enum = re.search(r'enum class EPDJoker : uint8_t \{ ([^}]*) \}', read('PDCore.h')).group(1).replace(' ', '').split(',')[:10]
    up_block = re.search(r'GPDUpper\[UpperJokerCount\] = \{(.*?)\n\};', core, re.S).group(1)
    uppers = re.findall(r'\{EPDJoker::(\w+), EPDJoker::(\w+), EPDUpperSpecial::(\w+)', up_block)
    star = re.search(r'bool UpperStar\(int U\)[^{]*\{([^}]*)\}', core, re.S)
    assert len(base_names) == 10 and len(recipes) == 10 and len(upper_names) == 30 and len(uppers) == 30

    out = []
    for j in range(10):
        hands = [all_langs(hand_ko[h]) for h in recipes[j]]
        out.append({'id': j, 'upper': False, 'name': all_langs(base_names[j]),
                    'recipe': {l: ' + '.join(h[l] for h in hands) for l in LANGS},
                    'ability': all_langs(base_abil[j])})
    for u, (a, b, sp) in enumerate(uppers):
        ia, ib = enum.index(a), enum.index(b)
        ab = [all_langs(special[sp])] if sp != 'None' else [all_langs(base_abil[ia]), all_langs(base_abil[ib])]
        out.append({'id': 10 + u, 'upper': True, 'name': all_langs(upper_names[u]), 'parents': [ia, ib],
                    'recipe': {l: f"{out[ia]['name'][l]} + {out[ib]['name'][l]}" for l in LANGS},
                    'ability': {l: ' · '.join(x[l] for x in ab) for l in LANGS},
                    'special': sp != 'None'})
    p = os.path.join(os.path.dirname(__file__), 'jokers.json')
    json.dump(out, open(p, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    print(p, len(out))


if __name__ == '__main__':
    main()
