use std::collections::HashMap;

/// Keeps track of how many units of each product are left.
#[derive(Debug, Default)]
pub struct Stock {
    levels: HashMap<String, u32>,
}

impl Stock {
    pub fn receive(&mut self, sku: &str, units: u32) {
        *self.levels.entry(sku.to_string()).or_insert(0) += units;
    }

    pub fn ship(&mut self, sku: &str, units: u32) -> Result<u32, String> {
        let level = self.levels.get_mut(sku).ok_or("unknown product")?;
        if *level < units {
            // TODO: allow back orders
            return Err(format!("only {} left", level));
        }
        *level -= units;
        Ok(*level)
    }
}

fn main() {
    let mut stock = Stock::default();
    stock.receive("A-100", 50);
    match stock.ship("A-100", 8) {
        Ok(left) => println!("{left} notebooks left"),
        Err(e) => eprintln!("cannot ship: {e}"),
    }
}
