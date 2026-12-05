#!/usr/bin/env python3
"""只读原CNF，复查证书所引用的完整奇偶组，并验证组合是否得到0=1。"""
import argparse
import hashlib
import json
from pathlib import Path


def read_cnf(path):
    header = None
    clauses, current = [], []
    for line in path.read_text(encoding='utf-8').splitlines():
        fields = line.split()
        if not fields or fields[0] == 'c':
            continue
        if fields[:2] == ['p', 'cnf'] and len(fields) == 4 and header is None:
            header = tuple(map(int, fields[2:]))
            if min(header) < 0:
                raise ValueError('Negative DIMACS count')
            continue
        if header is None:
            raise ValueError('Expected a DIMACS header')
        for literal in map(int, fields):
            if literal == 0:
                clauses.append(current)
                current = []
            elif abs(literal) <= header[0]:
                current.append(literal)
            else:
                raise ValueError('Literal outside the declared variable range')
    if header is None or current or len(clauses) != header[1]:
        raise ValueError('Incomplete DIMACS file or incorrect clause count')
    return header[0], clauses


def verify(cnf, certificate):
    data = json.loads(certificate.read_text(encoding='utf-8'))
    if hashlib.sha256(cnf.read_bytes()).hexdigest() != data['cnf_sha256']:
        raise ValueError('证书与原CNF的SHA-256不一致')
    variables, clauses = read_cnf(cnf)
    selected = data['selected_equation_indices']
    evidence = {row['equation_index']: row for row in data['source_evidence']}
    if (len(selected) != len(set(selected)) or len(evidence) != len(data['source_evidence'])
            or set(selected) != set(evidence)):
        raise ValueError('方程编号缺失或重复')
    coefficients, right_hand_side = set(), 0
    covered = set()
    for index in selected:
        row = evidence[index]
        group = row['variables']
        if row['kind'] != 'xor_group' or not 2 <= len(group) <= 6:
            raise ValueError('本验证器只接受完整2..6元奇偶组')
        if group != sorted(set(group)) or any(v < 1 or v > variables for v in group):
            raise ValueError('证书变量集合不合法')
        rhs = row['rhs']
        if rhs not in (0, 1):
            raise ValueError('奇偶右端不是0/1')
        observed = set()
        for clause_index in row['source_clause_indices']:
            if not 1 <= clause_index <= len(clauses):
                raise ValueError('引用子句越界')
            clause = set(clauses[clause_index - 1])
            if {abs(x) for x in clause} != set(group) or any(-x in clause for x in clause):
                raise ValueError('引用子句的变量集合或符号不符')
            observed.add(sum(1 << k for k, variable in enumerate(group) if -variable in clause))
            covered.add(clause_index)
        required = {mask for mask in range(1 << len(group)) if mask.bit_count() % 2 != rhs}
        if observed != required:
            raise ValueError('证书引用的子句未构成完整单侧奇偶模式')
        coefficients.symmetric_difference_update(group)
        right_hand_side ^= rhs
    if coefficients or right_hand_side != 1:
        raise ValueError('方程组合未得到0=1')
    return {'cnf_sha256': data['cnf_sha256'], 'variables': variables,
            'original_clauses': len(clauses), 'verified_equations': len(selected),
            'covered_original_clauses': len(covered), 'contradiction': '0=1', 'verified': True}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('cnf', type=Path)
    parser.add_argument('certificate', type=Path)
    args = parser.parse_args()
    print(json.dumps(verify(args.cnf, args.certificate), ensure_ascii=False, indent=2))
