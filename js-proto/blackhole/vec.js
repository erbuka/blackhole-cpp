
export class Vector2 {
  constructor(x, y) {
    this.x = x || 0;
    this.y = y || 0;
  }

  add(v) { return new Vector2(this.x + v.x, this.y + v.y) }
  sub(v) { return new Vector2(this.x - v.x, this.y - v.y) }
  length() { return Math.sqrt(this.x * this.x + this.y * this.y) }
  sqLength() { return this.x * this.x + this.y * this.y }
  scale(k) { return new Vector2(this.x * k, this.y * k) }
  clone() { return new Vector2(this.x, this.y) }

  normalize() {
    const len = this.length();
    return new Vector2(this.x / len, this.y / len);
  }

}

export function ray2(o, dir) {
  return { o, dir };
}



export function vec2(x, y) { return new Vector2(x, y); }
