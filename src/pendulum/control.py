import numpy as np
from scipy.linalg import solve_discrete_are


def lqr_gain(A, B, Q, R):
    """Return the discrete-time LQR gain K for u = -K x."""
    P = solve_discrete_are(A, B, Q, R)
    return np.linalg.solve(R + B.T @ P @ B, B.T @ P @ A)
