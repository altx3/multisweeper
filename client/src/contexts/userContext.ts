import { createContext } from "react";

import { User } from "../types/typings";

export interface UserContextType {
  user: User;
  setUser: (user: User) => void;
}

export const UserContext = createContext<UserContextType | undefined>(
  undefined
);
